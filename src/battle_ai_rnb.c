#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_ai_rnb.h"
#include "battle_ai_util.h"
#include "battle_stat_change.h"
#include "battle_util.h"
#include "item.h"
#include "move.h"
#include "pokemon.h"
#include "random.h"
#include "constants/abilities.h"
#include "constants/battle_ai.h"
#include "constants/battle_move_effects.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/moves.h"

/*
 * Move scoring modelled on the "Pokemon Run and Bun (1.07) AI document" by Croven.
 *
 * Every move gets a score and the highest score is used; ties are random.
 * The scores below are the numbers from that document. They are added to
 * AI_SCORE_DEFAULT (100), so "+6" in the document is 106 in the debug menu.
 *
 * The document does not list every move. Places where a rule had to be made up
 * are marked "Not in the document".
 *
 * Switching rules are in battle_ai_switch.c (search for "RunAndBun").
 */

#define RNB_USELESS        -20 // The document's "never used"
#define RNB_STATUS_DEFAULT 6   // Any non-attacking move without its own rule
#define RNB_CHANCE(chance) RandomPercentage(RNG_AI_RNB_CHANCE, chance)

struct RnbContext
{
    enum BattlerId atk;     // The AI's Pokemon
    enum BattlerId def;     // The target
    enum BattlerId partner; // The AI's ally, only meaningful if hasPartner
    enum Move move;
    enum MoveSlot slot;
    enum BattleMoveEffects effect;
    enum Ability abilityAtk;
    enum Ability abilityDef;
    enum HoldEffect itemAtk;
    bool32 hasPartner;
    bool32 faster;          // Speed ties count as faster
    bool32 firstTurn;
    s32 foeDamage;          // Highest roll of the target's best move
    bool32 foeKills;        // The target can knock out the AI's Pokemon right now
    bool32 foe2HKOs;
};

struct RnbStatStages
{
    s8 atk;
    s8 def;
    s8 spAtk;
    s8 spDef;
    s8 speed;
};

// Highest damage roll of the strongest move the attacker can select.
u32 RnbMaxDamage(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    u32 best = 0;
    enum Move *moves = GetMovesArray(battlerAtk);
    u32 moveLimitations = gAiLogicData->moveLimitations[battlerAtk];

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        if (IsMoveUnusable(i, moves[i], moveLimitations))
            continue;
        if (best < gAiLogicData->simulatedDmg[battlerAtk][battlerDef][i].maximum)
            best = gAiLogicData->simulatedDmg[battlerAtk][battlerDef][i].maximum;
    }
    return best;
}

static bool32 FoeCanKnockOut(enum BattlerId battlerFoe, enum BattlerId battlerAi)
{
    enum Move *moves = GetMovesArray(battlerFoe);
    u32 moveLimitations = gAiLogicData->moveLimitations[battlerFoe];

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        if (IsMoveUnusable(i, moves[i], moveLimitations))
            continue;
        if (gAiLogicData->simulatedDmg[battlerFoe][battlerAi][i].maximum >= gBattleMons[battlerAi].hp
         && !CanEndureHit(battlerFoe, battlerAi, moves[i])) // Sturdy, Focus Sash...
            return TRUE;
    }
    return FALSE;
}

// Rolled once per turn for each move, so every comparison in a turn agrees.
static u32 RolledDamage(struct RnbContext *ctx, enum MoveSlot slot)
{
    return gAiLogicData->simulatedDmg[ctx->atk][ctx->def][slot].random;
}

static bool32 MoveKills(struct RnbContext *ctx, enum MoveSlot slot)
{
    enum Move move = gBattleMons[ctx->atk].moves[slot];

    // One-hit KO moves show up as lethal damage, but they usually miss.
    if (GetMoveEffect(move) == EFFECT_FALSE_SWIPE || GetMoveEffect(move) == EFFECT_OHKO)
        return FALSE;
    return RolledDamage(ctx, slot) >= gBattleMons[ctx->def].hp
        && !CanEndureHit(ctx->atk, ctx->def, move);
}

static bool32 AiSeesAnyKill(struct RnbContext *ctx)
{
    u32 moveLimitations = gAiLogicData->moveLimitations[ctx->atk];

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        if (!IsMoveUnusable(i, gBattleMons[ctx->atk].moves[i], moveLimitations) && MoveKills(ctx, i))
            return TRUE;
    }
    return FALSE;
}

// These are never considered the highest damaging move.
static bool32 IsLeftOutOfDamageComparison(enum Move move)
{
    switch (GetMoveEffect(move))
    {
    case EFFECT_FINAL_GAMBIT:
    case EFFECT_ROLLOUT:
    case EFFECT_FUTURE_SIGHT:
    case EFFECT_REFLECT_DAMAGE:
    case EFFECT_OHKO:
        return TRUE;
    default:
        return IsExplosionMove(move)
            || move == MOVE_RELIC_SONG
            || move == MOVE_METEOR_BEAM
            || MoveHasAdditionalEffect(move, MOVE_EFFECT_WRAP);
    }
}

// The general "is this move pointless right now" check, shared with the regular AI.
static bool32 IsUselessMove(struct RnbContext *ctx, enum Move move, enum MoveSlot slot)
{
    bool32 isStatus = IsBattleMoveStatus(move);
    s32 threshold = 8;

    if (!isStatus && GetMoveEffect(move) != EFFECT_REFLECT_DAMAGE
     && gAiLogicData->simulatedDmg[ctx->atk][ctx->def][slot].maximum == 0)
        return TRUE;

    switch (GetMoveEffect(move))
    {
    // Scored completely by the rules in this file.
    case EFFECT_SUBSTITUTE:
    case EFFECT_BATON_PASS:
    case EFFECT_FINAL_GAMBIT:
    case EFFECT_REFLECT_DAMAGE:
    case EFFECT_SUCKER_PUNCH:
    case EFFECT_TRICK_ROOM:
    case EFFECT_KNOCK_OFF:
        return FALSE;
    case EFFECT_PROTECT:
        switch (GetMoveProtectMethod(move))
        {
        case PROTECT_QUICK_GUARD:
        case PROTECT_WIDE_GUARD:
        case PROTECT_CRAFTY_SHIELD:
        case PROTECT_MAT_BLOCK:
            break;
        default:
            return FALSE;
        }
        break;
    // Healing at high HP is only discouraged, see ScoreRecovery.
    case EFFECT_RESTORE_HP:
    case EFFECT_ROOST:
    case EFFECT_REST:
    case EFFECT_MORNING_SUN:
    case EFFECT_SYNTHESIS:
    case EFFECT_MOONLIGHT:
        threshold = 10;
        break;
    default:
        break;
    }

    enum MoveSlot storedSlot = gAiThinkingStruct->movesetIndex;
    gAiThinkingStruct->movesetIndex = slot;
    s32 result = AI_CheckBadMove(ctx->atk, ctx->def, move, AI_SCORE_DEFAULT);
    gAiThinkingStruct->movesetIndex = storedSlot;

    return result <= AI_SCORE_DEFAULT - threshold;
}

// All killing moves count as the highest damaging move.
static bool32 IsHighestDamagingMove(struct RnbContext *ctx, bool32 kills)
{
    u32 damage = RolledDamage(ctx, ctx->slot);
    u32 moveLimitations = gAiLogicData->moveLimitations[ctx->atk];

    if (IsLeftOutOfDamageComparison(ctx->move))
        return FALSE;
    if (kills)
        return TRUE;

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move move = gBattleMons[ctx->atk].moves[i];

        if (i == ctx->slot
         || IsMoveUnusable(i, move, moveLimitations)
         || IsBattleMoveStatus(move)
         || IsLeftOutOfDamageComparison(move))
            continue;
        if ((RolledDamage(ctx, i) > damage || MoveKills(ctx, i)) && !IsUselessMove(ctx, move, i))
            return FALSE;
    }
    return TRUE;
}

static bool32 IsAnyoneOnAiSideSlower(struct RnbContext *ctx)
{
    for (enum BattlerId ai = 0; ai < gBattlersCount; ai++)
    {
        if (!IsBattlerAlive(ai) || (ai != ctx->atk && !IsBattlerAlly(ai, ctx->atk)))
            continue;
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        {
            if (!IsBattlerAlive(foe) || foe == ctx->atk || IsBattlerAlly(foe, ctx->atk))
                continue;
            if (AI_IsSlower(ai, foe, MOVE_NONE, MOVE_NONE, DONT_CONSIDER_PRIORITY))
                return TRUE;
        }
    }
    return FALSE;
}

static bool32 AiSideHasHex(struct RnbContext *ctx)
{
    return HasMove(ctx->atk, MOVE_HEX) || (ctx->hasPartner && HasMove(ctx->partner, MOVE_HEX));
}

// "Contrary, Clear Body, or White Smoke"
static bool32 IgnoresStatDrops(enum Ability ability)
{
    return ability == ABILITY_CONTRARY || ability == ABILITY_CLEAR_BODY || ability == ABILITY_WHITE_SMOKE;
}

static bool32 HasAttackOfCategory(enum BattlerId battler, enum DamageCategory category)
{
    return HasMoveWithCategory(battler, category);
}

static bool32 OnlyAttacksWithCategory(enum BattlerId battler, enum DamageCategory category)
{
    return HasMoveWithCategory(battler, category) && HasOnlyMovesWithCategory(battler, category, TRUE);
}

// "Poison, Burn, Cursed, Infatuated, Perish Songed, Leech Seeded, Yawned"
static bool32 HasProtectAilment(enum BattlerId battler)
{
    return (gBattleMons[battler].status1 & (STATUS1_PSN_ANY | STATUS1_BURN))
        || gBattleMons[battler].volatiles.cursed
        || gBattleMons[battler].volatiles.infatuation
        || gBattleMons[battler].volatiles.perishSong
        || gBattleMons[battler].volatiles.leechSeed
        || gBattleMons[battler].volatiles.yawn;
}

static bool32 ShouldRecoverRnb(struct RnbContext *ctx, u32 healPercent)
{
    u32 hp = gBattleMons[ctx->atk].hp;
    u32 maxHP = gBattleMons[ctx->atk].maxHP;
    u32 heal = maxHP * healPercent / 100;
    u32 hpPercent = GetHealthPercentage(ctx->atk);

    if (gBattleMons[ctx->atk].status1 & STATUS1_TOXIC_POISON)
        return FALSE;
    if (ctx->foeDamage >= heal)
        return FALSE;

    if (ctx->faster)
    {
        if (ctx->foeKills)
            return ctx->foeDamage < min(hp + heal, maxHP);
        if (hpPercent <= 40)
            return TRUE;
        if (hpPercent < 66)
            return RNB_CHANCE(50);
    }
    else
    {
        if (hpPercent < 50)
            return TRUE;
        if (hpPercent < 70)
            return RNB_CHANCE(75);
    }
    return FALSE;
}

static s32 ScoreRecovery(struct RnbContext *ctx)
{
    if (IsBattlerAtMaxHp(ctx->atk))
        return RNB_USELESS;
    if (GetHealthPercentage(ctx->atk) >= 85)
        return -6;

    switch (ctx->effect)
    {
    case EFFECT_REST:
        if (!ShouldRecoverRnb(ctx, 100))
            return 5;
        if (ctx->itemAtk == HOLD_EFFECT_CURE_SLP
         || ctx->itemAtk == HOLD_EFFECT_CURE_STATUS
         || HasMoveWithEffect(ctx->atk, EFFECT_SLEEP_TALK)
         || HasMoveWithEffect(ctx->atk, EFFECT_SNORE)
         || ctx->abilityAtk == ABILITY_SHED_SKIN
         || ctx->abilityAtk == ABILITY_EARLY_BIRD
         || (ctx->abilityAtk == ABILITY_HYDRATION && (AI_GetWeather() & B_WEATHER_RAIN)))
            return 8;
        return 7;
    case EFFECT_MORNING_SUN:
    case EFFECT_SYNTHESIS:
    case EFFECT_MOONLIGHT:
        if ((AI_GetWeather() & B_WEATHER_SUN) && ShouldRecoverRnb(ctx, 67))
            return 7;
        break;
    default:
        break;
    }
    return ShouldRecoverRnb(ctx, 50) ? 7 : 5;
}

static struct RnbStatStages GetStatusMoveStages(enum Move move)
{
    struct RnbStatStages stages = {0};

    for (u32 i = 0; i < GetMoveAdditionalEffectCount(move); i++)
    {
        const struct AdditionalEffect *effect = GetMoveAdditionalEffectById(move, i);
        s32 sign;

        if (effect->moveEffect == STAT_CHANGE_EFFECT_PLUS)
            sign = 1;
        else if (effect->moveEffect == STAT_CHANGE_EFFECT_MINUS)
            sign = -1;
        else
            continue;
        stages.atk += sign * (s32)effect->attack;
        stages.def += sign * (s32)effect->defense;
        stages.spAtk += sign * (s32)effect->spAtk;
        stages.spDef += sign * (s32)effect->spDef;
        stages.speed += sign * (s32)effect->speed;
    }
    return stages;
}

static s32 SlowAnd2HKOdPenalty(struct RnbContext *ctx)
{
    return (!ctx->faster && ctx->foe2HKOs) ? -5 : 0;
}

static s32 ScoreOffensiveSetup(struct RnbContext *ctx)
{
    s32 score = 6 + SlowAnd2HKOdPenalty(ctx);

    if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef))
        score += 3;
    return score;
}

static s32 ScoreDefensiveSetup(struct RnbContext *ctx, bool32 raisesBothDefenses)
{
    s32 score = 6 + SlowAnd2HKOdPenalty(ctx);

    if (RNB_CHANCE(95))
    {
        if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef))
            score += 2;
        if (raisesBothDefenses
         && (gBattleMons[ctx->atk].statStages[STAT_DEF] < DEFAULT_STAT_STAGE + 2
          || gBattleMons[ctx->atk].statStages[STAT_SPDEF] < DEFAULT_STAT_STAGE + 2))
            score += 2;
    }
    return score;
}

// Tail Glow, Nasty Plot, Work Up
static s32 ScoreSpecialSetup(struct RnbContext *ctx, bool32 fromContraryAttack)
{
    s32 score = 6;

    if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef))
    {
        score += 3;
    }
    else if (ctx->foeDamage * 3 < gBattleMons[ctx->atk].hp)
    {
        score += 1;
        if (ctx->faster)
            score += 1;
    }
    if (!fromContraryAttack)
        score += SlowAnd2HKOdPenalty(ctx);
    if (gBattleMons[ctx->atk].statStages[STAT_SPATK] >= DEFAULT_STAT_STAGE + 2)
        score -= 1;
    return score;
}

// Coil, Bulk Up, No Retreat (physical), Calm Mind, Quiver Dance (special)
static s32 ScoreMixedSetup(struct RnbContext *ctx, enum DamageCategory category)
{
    if (OnlyAttacksWithCategory(ctx->def, category))
        return ScoreDefensiveSetup(ctx, FALSE);
    return ScoreOffensiveSetup(ctx);
}

static s32 ScoreShellSmash(struct RnbContext *ctx)
{
    s32 score = 6;
    s32 damageAfter = ctx->foeDamage;

    if (gBattleMons[ctx->atk].statStages[STAT_ATK] >= DEFAULT_STAT_STAGE + 1
     || gBattleMons[ctx->atk].statStages[STAT_ATK] == MAX_STAT_STAGE
     || gBattleMons[ctx->atk].statStages[STAT_SPATK] == MAX_STAT_STAGE)
        return RNB_USELESS;

    if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef))
        score += 3;

    // If the AI is slower, it gets hit before its defenses drop.
    if (ctx->faster && ctx->itemAtk != HOLD_EFFECT_WHITE_HERB)
        damageAfter = damageAfter * 3 / 2;
    if (damageAfter >= gBattleMons[ctx->atk].hp)
        score -= 2;
    else
        score += 2;
    return score;
}

static s32 ScoreBellyDrum(struct RnbContext *ctx)
{
    s32 maxHP = gBattleMons[ctx->atk].maxHP;
    s32 hpAfter = gBattleMons[ctx->atk].hp - maxHP / 2;

    if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef))
        return 9;
    if (ctx->itemAtk == HOLD_EFFECT_RESTORE_PCT_HP && hpAfter <= maxHP / 2) // Sitrus Berry
        hpAfter += maxHP * GetItemHoldEffectParam(gBattleMons[ctx->atk].item) / 100;
    return ctx->foeDamage < hpAfter ? 8 : 4;
}

static s32 ScoreSelfStatChange(struct RnbContext *ctx)
{
    struct RnbStatStages stages = GetStatusMoveStages(ctx->move);
    bool32 raisesOffense = stages.atk > 0 || stages.spAtk > 0;
    bool32 raisesDefense = stages.def > 0 || stages.spDef > 0;

    // Agility, Rock Polish, Autotomize
    if (stages.speed > 0 && !raisesOffense && !raisesDefense)
        return ctx->faster ? RNB_USELESS : 7;

    if (ctx->foeKills)
        return RNB_USELESS;
    if (ctx->abilityDef == ABILITY_UNAWARE && ctx->move != MOVE_SWORDS_DANCE && ctx->move != MOVE_HOWL)
        return RNB_USELESS;

    if (stages.def < 0 && stages.spDef < 0 && raisesOffense)
        return ScoreShellSmash(ctx);
    if (stages.atk > 0 && raisesDefense) // Includes No Retreat and Curse
        return ScoreMixedSetup(ctx, DAMAGE_CATEGORY_PHYSICAL);
    if (stages.spAtk > 0 && raisesDefense)
        return ScoreMixedSetup(ctx, DAMAGE_CATEGORY_SPECIAL);
    if (stages.spAtk > 0)
        return ScoreSpecialSetup(ctx, FALSE);
    if (stages.atk > 0)
        return ScoreOffensiveSetup(ctx);
    // Not in the document: Double Team and Minimize are treated as defensive setup.
    return ScoreDefensiveSetup(ctx, stages.def > 0 && stages.spDef > 0);
}

// Shared by Explosion-type moves and Memento, which roll the same odds.
static bool32 RollSacrifice(struct RnbContext *ctx)
{
    u32 hpPercent = GetHealthPercentage(ctx->atk);

    if (hpPercent < 33)
        return RNB_CHANCE(70);
    if (hpPercent < 66)
        return RNB_CHANCE(50);
    return RNB_CHANCE(5);
}

static s32 ScoreExplosion(struct RnbContext *ctx)
{
    u32 hpPercent = GetHealthPercentage(ctx->atk);
    s32 score;

    if (hpPercent < 10)
        score = 10;
    else if (!RollSacrifice(ctx))
        score = 0;
    else
        score = hpPercent < 33 ? 8 : 7;

    if (CountUsablePartyMons(ctx->atk) == 0)
    {
        if (CountUsablePartyMons(ctx->def) != 0)
            return RNB_USELESS;
        score -= 1;
    }
    return score;
}

static s32 ScoreProtect(struct RnbContext *ctx)
{
    s32 score = 6;
    u32 uses = gBattleMons[ctx->atk].volatiles.consecutiveMoveUses;

    if (uses >= 2 || (uses == 1 && RNB_CHANCE(50)))
        return RNB_USELESS;
    if (BattlerWillFaintFromSecondaryDamage(ctx->atk, ctx->abilityAtk)
     || BattlerWillFaintFromWeather(ctx->atk, ctx->abilityAtk))
        return RNB_USELESS;
    if (IsBattlerIncapacitated(ctx->def, ctx->abilityDef)) // Not in the document: nothing to protect from
        return RNB_USELESS;

    if (HasProtectAilment(ctx->atk))
        score -= 2;
    if (HasProtectAilment(ctx->def))
        score += 1;
    if (ctx->firstTurn && !IsDoubleBattle())
        score -= 1;
    return score;
}

static s32 ScoreSubstitute(struct RnbContext *ctx)
{
    s32 score = 6;

    if (gBattleMons[ctx->atk].volatiles.substitute
     || ctx->abilityDef == ABILITY_INFILTRATOR
     || gBattleMons[ctx->atk].hp <= gBattleMons[ctx->atk].maxHP / 2)
        return RNB_USELESS;

    if (gBattleMons[ctx->def].status1 & STATUS1_SLEEP)
        score += 2;
    if (gBattleMons[ctx->def].volatiles.leechSeed && ctx->faster)
        score += 2;
    if (RNB_CHANCE(50))
        score -= 1;
    if (HasMoveWithFlag(ctx->def, IsSoundMove))
        score -= 8;
    return score;
}

static s32 ScoreParalysis(struct RnbContext *ctx)
{
    s32 score = 7;
    u32 aiSpeed = gAiLogicData->speedStats[ctx->atk];
    u32 foeSpeed = gAiLogicData->speedStats[ctx->def];

    if ((foeSpeed > aiSpeed && foeSpeed / 4 < aiSpeed)
     || HasMove(ctx->atk, MOVE_HEX)
     || HasMoveWithAdditionalEffect(ctx->atk, MOVE_EFFECT_FLINCH)
     || gBattleMons[ctx->def].volatiles.infatuation
     || gBattleMons[ctx->def].volatiles.confusionTimer > 0)
        score = 8;
    if (RNB_CHANCE(50))
        score -= 1;
    return score;
}

static s32 ScoreSleep(struct RnbContext *ctx)
{
    s32 score = 6;

    if (RNB_CHANCE(25) && !AiSeesAnyKill(ctx))
    {
        score += 1; // Moves that cannot put the target to sleep were already ruled out
        if ((HasMoveWithEffect(ctx->atk, EFFECT_DREAM_EATER) || HasMoveWithEffect(ctx->atk, EFFECT_NIGHTMARE))
         && !HasMoveWithEffect(ctx->def, EFFECT_SNORE)
         && !HasMoveWithEffect(ctx->def, EFFECT_SLEEP_TALK))
            score += 1;
        if (AiSideHasHex(ctx))
            score += 1;
    }
    return score;
}

static s32 ScorePoison(struct RnbContext *ctx)
{
    if (RNB_CHANCE(38)
     && !AiSeesAnyKill(ctx)
     && GetHealthPercentage(ctx->def) > 20
     && (HasMove(ctx->atk, MOVE_HEX)
      || HasMove(ctx->atk, MOVE_VENOM_DRENCH)
      || HasMove(ctx->atk, MOVE_VENOSHOCK)
      || ctx->abilityAtk == ABILITY_MERCILESS)
     && !HasDamagingMove(ctx->def))
        return 8;
    return 6;
}

static s32 ScoreBurn(struct RnbContext *ctx)
{
    s32 score = 6;

    if (RNB_CHANCE(37))
    {
        if (HasAttackOfCategory(ctx->def, DAMAGE_CATEGORY_PHYSICAL))
            score += 1;
        if (AiSideHasHex(ctx))
            score += 1;
    }
    return score;
}

static s32 ScoreStatusCondition(struct RnbContext *ctx)
{
    switch (GetMoveNonVolatileStatus(ctx->move))
    {
    case MOVE_EFFECT_SLEEP:
        return ScoreSleep(ctx);
    case MOVE_EFFECT_PARALYSIS:
        return ScoreParalysis(ctx);
    case MOVE_EFFECT_BURN:
        return ctx->abilityDef == ABILITY_MAGIC_GUARD ? RNB_USELESS : ScoreBurn(ctx);
    case MOVE_EFFECT_POISON:
    case MOVE_EFFECT_TOXIC:
        return ctx->abilityDef == ABILITY_MAGIC_GUARD ? RNB_USELESS : ScorePoison(ctx);
    default:
        return RNB_STATUS_DEFAULT;
    }
}

static s32 ScoreScreen(struct RnbContext *ctx, bool32 foeHasMatchingAttack)
{
    s32 score = 6;

    if (foeHasMatchingAttack)
    {
        if (ctx->itemAtk == HOLD_EFFECT_LIGHT_CLAY)
            score += 1;
        if (RNB_CHANCE(50))
            score += 1;
    }
    return score;
}

static s32 ScoreHazard(struct RnbContext *ctx, u32 layers)
{
    s32 score = ctx->firstTurn ? 8 : 6;

    if (RNB_CHANCE(75))
        score += 1;
    if (layers > 0)
        score -= 1;
    return score;
}

static s32 ScoreEncore(struct RnbContext *ctx)
{
    enum Move lastMove = gAiLogicData->lastUsedMove[ctx->def];

    if (IsBattlersFirstTurn(ctx->def))
        return RNB_USELESS;
    if (!ctx->faster)
        return RNB_CHANCE(50) ? 6 : 5;
    // "It mostly boils down to non-damaging moves."
    if (IsMoveValid(lastMove) && IsBattleMoveStatus(lastMove))
        return 7;
    return 5; // Not in the document
}

static s32 ScoreCounter(struct RnbContext *ctx)
{
    s32 score = 6;
    u32 categories = GetMoveReflectDamage_DamageCategories(ctx->move);
    bool32 canReflect = FALSE;
    bool32 onlyReflectable = TRUE;

    for (enum DamageCategory category = DAMAGE_CATEGORY_PHYSICAL; category <= DAMAGE_CATEGORY_SPECIAL; category++)
    {
        if (!HasMoveWithCategory(ctx->def, category))
            continue;
        if (categories & (1u << category))
            canReflect = TRUE;
        else
            onlyReflectable = FALSE;
    }
    if (!canReflect || gAiLogicData->effectiveness[ctx->atk][ctx->def][ctx->slot] == UQ_4_12(0.0))
        return RNB_USELESS; // Not in the document: it could never do anything

    if (onlyReflectable)
    {
        if (ctx->foeDamage < gBattleMons[ctx->atk].hp)
            score += RNB_CHANCE(80) ? 2 : 0;
        else if (!ctx->foeKills) // Saved by Sturdy or Focus Sash
            score += 2;
    }
    if (ctx->faster && RNB_CHANCE(25))
        score -= 1;
    if (HasMoveWithCategory(ctx->def, DAMAGE_CATEGORY_STATUS) && RNB_CHANCE(25))
        score -= 1;
    return score;
}

static s32 ScoreTrick(struct RnbContext *ctx)
{
    switch (ctx->itemAtk)
    {
    case HOLD_EFFECT_TOXIC_ORB:
    case HOLD_EFFECT_FLAME_ORB:
    case HOLD_EFFECT_BLACK_SLUDGE:
        return RNB_CHANCE(50) ? 7 : 6;
    case HOLD_EFFECT_IRON_BALL:
    case HOLD_EFFECT_LAGGING_TAIL:
    case HOLD_EFFECT_STICKY_BARB:
        return 7;
    default:
        return 5;
    }
}

static bool32 FoeSharesAMove(struct RnbContext *ctx)
{
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        if (gBattleMons[ctx->atk].moves[i] != MOVE_NONE && HasMove(ctx->def, gBattleMons[ctx->atk].moves[i]))
            return TRUE;
    }
    return FALSE;
}

static s32 ScoreStatusMove(struct RnbContext *ctx)
{
    enum BattleSide foeSide = GetBattlerSide(ctx->def);
    enum MoveTarget target = AI_GetBattlerMoveTargetType(ctx->atk, ctx->move);

    switch (ctx->effect)
    {
    case EFFECT_STEALTH_ROCK:
        return ScoreHazard(ctx, 0);
    case EFFECT_SPIKES:
        return ScoreHazard(ctx, gSideTimers[foeSide].spikesAmount);
    case EFFECT_TOXIC_SPIKES:
        return ScoreHazard(ctx, gSideTimers[foeSide].toxicSpikesAmount);
    case EFFECT_STICKY_WEB:
        return (ctx->firstTurn ? 9 : 6) + (RNB_CHANCE(75) ? 3 : 0);
    case EFFECT_PROTECT:
        return ScoreProtect(ctx);
    case EFFECT_IMPRISON:
        return FoeSharesAMove(ctx) ? 9 : RNB_USELESS;
    case EFFECT_BATON_PASS:
        if (CountUsablePartyMons(ctx->atk) == 0)
            return RNB_USELESS;
        return (gBattleMons[ctx->atk].volatiles.substitute || AnyStatIsRaised(ctx->atk)) ? 14 : 0;
    case EFFECT_TAILWIND:
        return IsAnyoneOnAiSideSlower(ctx) ? 9 : 5;
    case EFFECT_TRICK_ROOM:
        if ((gFieldStatuses & STATUS_FIELD_TRICK_ROOM) || PartnerMoveEffectIs(ctx->partner, EFFECT_TRICK_ROOM))
            return RNB_USELESS;
        return IsAnyoneOnAiSideSlower(ctx) ? 10 : 5;
    case EFFECT_ROLE_PLAY: // Only worthwhile when copying a partner
        return RNB_USELESS;
    case EFFECT_TERRAIN:
        return ctx->itemAtk == HOLD_EFFECT_TERRAIN_EXTENDER ? 9 : 8;
    case EFFECT_REFLECT:
        return ScoreScreen(ctx, HasAttackOfCategory(ctx->def, DAMAGE_CATEGORY_PHYSICAL));
    case EFFECT_LIGHT_SCREEN:
        return ScoreScreen(ctx, HasAttackOfCategory(ctx->def, DAMAGE_CATEGORY_SPECIAL));
    case EFFECT_AURORA_VEIL: // Not in the document: counts as both screens
        return ScoreScreen(ctx, HasDamagingMove(ctx->def));
    case EFFECT_SUBSTITUTE:
        return ScoreSubstitute(ctx);
    case EFFECT_MEMENTO:
        if (GetHealthPercentage(ctx->atk) < 10)
            return 16;
        if (!RollSacrifice(ctx))
            return 6;
        return GetHealthPercentage(ctx->atk) < 33 ? 14 : 13;
    case EFFECT_HEALING_WISH: // Not in the document: same odds as Explosion
    case EFFECT_LUNAR_DANCE:
        return CountUsablePartyMons(ctx->atk) == 0 ? RNB_USELESS : ScoreExplosion(ctx);
    case EFFECT_NON_VOLATILE_STATUS:
    case EFFECT_YAWN:
    case EFFECT_DARK_VOID:
        return ScoreStatusCondition(ctx);
    case EFFECT_LEECH_SEED:
        return ctx->abilityDef == ABILITY_MAGIC_GUARD ? RNB_USELESS : RNB_STATUS_DEFAULT;
    case EFFECT_TRICK:
        return ScoreTrick(ctx);
    case EFFECT_BELLY_DRUM:
    case EFFECT_STAT_CHANGE_HALF_HP:
        return ScoreBellyDrum(ctx);
    case EFFECT_FOCUS_ENERGY:
    case EFFECT_LASER_FOCUS:
        if (ctx->abilityDef == ABILITY_SHELL_ARMOR || ctx->abilityDef == ABILITY_BATTLE_ARMOR)
            return RNB_USELESS;
        if (ctx->abilityAtk == ABILITY_SUPER_LUCK
         || ctx->abilityAtk == ABILITY_SNIPER
         || ctx->itemAtk == HOLD_EFFECT_SCOPE_LENS
         || HasMoveWithCriticalHitChance(ctx->atk))
            return 7;
        return 6;
    case EFFECT_DESTINY_BOND:
        if (!ctx->faster)
            return RNB_CHANCE(50) ? 6 : 5;
        return (ctx->foeKills && RNB_CHANCE(81)) ? 7 : 6;
    case EFFECT_RESTORE_HP:
    case EFFECT_ROOST:
    case EFFECT_STRENGTH_SAP:
    case EFFECT_MORNING_SUN:
    case EFFECT_SYNTHESIS:
    case EFFECT_MOONLIGHT:
    case EFFECT_REST:
    case EFFECT_SHORE_UP: // The rest are not in the document
    case EFFECT_SWALLOW:
    case EFFECT_WISH:
        return ScoreRecovery(ctx);
    case EFFECT_TAUNT:
        if (HasMoveWithEffect(ctx->def, EFFECT_TRICK_ROOM) && !(gFieldStatuses & STATUS_FIELD_TRICK_ROOM))
            return 9;
        if (HasMoveWithEffect(ctx->def, EFFECT_DEFOG)
         && (gSideStatuses[GetBattlerSide(ctx->atk)] & SIDE_STATUS_AURORA_VEIL)
         && ctx->faster)
            return 9;
        return 5;
    case EFFECT_ENCORE:
        return ScoreEncore(ctx);
    case EFFECT_REFLECT_DAMAGE:
        return ScoreCounter(ctx);
    case EFFECT_CURSE:
        if (IS_BATTLER_OF_TYPE(ctx->atk, TYPE_GHOST))
            return ctx->abilityDef == ABILITY_MAGIC_GUARD ? RNB_USELESS : RNB_STATUS_DEFAULT;
        return ScoreSelfStatChange(ctx);
    case EFFECT_AUTOTOMIZE:
    case EFFECT_STOCKPILE:
    case EFFECT_STUFF_CHEEKS:
    case EFFECT_NO_RETREAT:
    case EFFECT_GROWTH:
    case EFFECT_MINIMIZE:
    case EFFECT_DEFENSE_CURL:
    case EFFECT_TIDY_UP:
    case EFFECT_GEOMANCY:
    case EFFECT_CLANGOROUS_SOUL:
    case EFFECT_EXTREME_EVOBOOST:
    case EFFECT_TAKE_HEART:
        return ScoreSelfStatChange(ctx);
    case EFFECT_STAT_CHANGE:
        if (target == TARGET_USER || target == TARGET_USER_AND_ALLY)
            return ScoreSelfStatChange(ctx);
        if (IsStatRaisingMove(ctx->move)) // Decorate would help the opponent
            return RNB_USELESS;
        return RNB_STATUS_DEFAULT;
    default:
        return RNB_STATUS_DEFAULT;
    }
}

// Overheat, Leaf Storm and Superpower are setup moves for a Pokemon with Contrary.
static s32 ScoreContraryAttack(struct RnbContext *ctx)
{
    for (u32 i = 0; i < GetMoveAdditionalEffectCount(ctx->move); i++)
    {
        const struct AdditionalEffect *effect = GetMoveAdditionalEffectById(ctx->move, i);

        if (!effect->self || effect->moveEffect != MOVE_EFFECT_STAT_MINUS)
            continue;
        if (effect->spAtk >= 2)
            return ScoreSpecialSetup(ctx, TRUE);
        if (effect->attack > 0 && effect->defense > 0)
        {
            bool32 incapacitated = IsBattlerIncapacitated(ctx->def, ctx->abilityDef);

            if (!OnlyAttacksWithCategory(ctx->def, DAMAGE_CATEGORY_PHYSICAL))
                return 6 + (incapacitated ? 3 : 0);
            return 6 + (incapacitated && RNB_CHANCE(95) ? 2 : 0);
        }
    }
    return 0;
}

// Icy Wind, Trop Kick, Skitter Smack, Acid Spray...
static s32 ScoreGuaranteedStatDrop(struct RnbContext *ctx, bool32 highestDamage)
{
    for (u32 i = 0; i < GetMoveAdditionalEffectCount(ctx->move); i++)
    {
        const struct AdditionalEffect *effect = GetMoveAdditionalEffectById(ctx->move, i);
        bool32 applies;

        if (effect->self || effect->onlyIfTargetRaisedStats
         || effect->moveEffect != MOVE_EFFECT_STAT_MINUS
         || (effect->chance != 100 && effect->chance != 0))
            continue;

        if (effect->spDef >= 2)
            return 6; // Even when it is the highest damaging move
        if (highestDamage)
            continue;

        if (effect->speed > 0)
            applies = !ctx->faster;
        else if (effect->attack > 0)
            applies = HasAttackOfCategory(ctx->def, DAMAGE_CATEGORY_PHYSICAL);
        else if (effect->spAtk > 0)
            applies = HasAttackOfCategory(ctx->def, DAMAGE_CATEGORY_SPECIAL);
        else
            continue;

        s32 score = (applies && !IgnoresStatDrops(ctx->abilityDef)) ? 6 : 5;
        if (IsDoubleBattle() && AI_GetBattlerMoveTargetType(ctx->atk, ctx->move) == TARGET_BOTH)
            score += 1;
        return score;
    }
    return 0;
}

// Power-Up Punch, Charge Beam and similar count as setup when deciding if it is too dangerous.
static bool32 IsAttackThatSetsUp(enum Move move)
{
    if (move == MOVE_CHARGE_BEAM)
        return TRUE;

    for (u32 i = 0; i < GetMoveAdditionalEffectCount(move); i++)
    {
        const struct AdditionalEffect *effect = GetMoveAdditionalEffectById(move, i);

        if (effect->self
         && effect->moveEffect == MOVE_EFFECT_STAT_PLUS
         && effect->chance == 100
         && (effect->attack > 0 || effect->spAtk > 0))
            return TRUE;
    }
    return FALSE;
}

// Attacks that also hit the AI's own partner.
static s32 ScoreFriendlyFire(struct RnbContext *ctx)
{
    if (!ctx->hasPartner || AI_GetBattlerMoveTargetType(ctx->atk, ctx->move) != TARGET_FOES_AND_ALLY)
        return 0;

    bool32 isQuake = ctx->effect == EFFECT_EARTHQUAKE || ctx->effect == EFFECT_MAGNITUDE;
    bool32 hitsPartner = gAiLogicData->simulatedDmg[ctx->atk][ctx->partner][ctx->slot].maximum != 0;

    if (isQuake)
    {
        if (PartnerMoveEffectIs(ctx->partner, EFFECT_MAGNET_RISE)
         && AI_IsFaster(ctx->partner, ctx->atk, MOVE_NONE, MOVE_NONE, DONT_CONSIDER_PRIORITY))
            hitsPartner = FALSE;
        if (!hitsPartner)
            return 2;
        if (IS_BATTLER_ANY_TYPE(ctx->partner, TYPE_FIRE, TYPE_POISON, TYPE_ELECTRIC, TYPE_ROCK))
            return -10;
        return -3;
    }
    // Not in the document: Surf, Discharge and so on use the Earthquake penalty.
    return hitsPartner ? -3 : 0;
}

static s32 ScoreAttack(struct RnbContext *ctx)
{
    s32 score = 0;
    s32 priority = GetBattleMovePriority(ctx->atk, ctx->abilityAtk, ctx->move);
    u32 foeHpPercent = GetHealthPercentage(ctx->def);
    bool32 kills = MoveKills(ctx, ctx->slot);
    bool32 highestDamage;

    // These ignore the normal damage scoring.
    if (IsExplosionMove(ctx->move))
        return ScoreExplosion(ctx) + ScoreFriendlyFire(ctx);
    if (ctx->effect == EFFECT_ROLLOUT)
        return 7;
    if (ctx->effect == EFFECT_FINAL_GAMBIT)
    {
        if (ctx->faster && gBattleMons[ctx->atk].hp > gBattleMons[ctx->def].hp)
            return 8;
        return (ctx->faster && ctx->foeKills) ? 7 : 6;
    }
    if (ctx->effect == EFFECT_REFLECT_DAMAGE)
        return ScoreCounter(ctx);
    if (ctx->effect == EFFECT_OHKO) // Not in the document
        return 6;

    if (ctx->foeKills && IsAttackThatSetsUp(ctx->move))
        return RNB_USELESS;
    if (ctx->move == MOVE_METEOR_BEAM && ctx->itemAtk != HOLD_EFFECT_POWER_HERB)
        return RNB_USELESS;
    if (ctx->move == MOVE_RELIC_SONG && gBattleMons[ctx->atk].species == SPECIES_MELOETTA_PIROUETTE)
        return RNB_USELESS;
    if (ctx->effect == EFFECT_SUCKER_PUNCH && gAiLogicData->lastUsedMove[ctx->atk] == ctx->move && RNB_CHANCE(50))
        return RNB_USELESS;

    highestDamage = IsHighestDamagingMove(ctx, kills);
    if (highestDamage)
        score += RandomPercentage(RNG_AI_RNB_HIGHEST_DAMAGE, 80) ? 6 : 8;
    if (kills)
    {
        score += (ctx->faster || priority > 0) ? 6 : 3;
        if (IsMoxieTypeAbility(ctx->abilityAtk))
            score += 1;
    }
    if (GetMoveCriticalHitStage(ctx->move) > 0
     && gAiLogicData->effectiveness[ctx->atk][ctx->def][ctx->slot] >= UQ_4_12(2.0)
     && RNB_CHANCE(50))
        score += 1;
    if (priority > 0 && !ctx->faster && ctx->foeKills)
        score += 11;

    score += ScoreGuaranteedStatDrop(ctx, highestDamage);
    score += ScoreFriendlyFire(ctx);
    if (ctx->abilityAtk == ABILITY_CONTRARY && !highestDamage && !kills)
        score += ScoreContraryAttack(ctx);
    if (MoveHasAdditionalEffect(ctx->move, MOVE_EFFECT_WRAP))
        score += RandomPercentage(RNG_AI_RNB_HIGHEST_DAMAGE, 80) ? 6 : 8;

    switch (ctx->effect)
    {
    case EFFECT_FUTURE_SIGHT:
        score += (ctx->faster && ctx->foeKills) ? 8 : 6;
        break;
    case EFFECT_PURSUIT:
        if (kills || foeHpPercent < 20)
            score += 10;
        else if (foeHpPercent < 40 && RNB_CHANCE(50))
            score += 8;
        if (ctx->faster)
            score += 3;
        break;
    case EFFECT_FELL_STINGER: // Totals of 21/23 when faster, 15/17 when slower
        if (kills && gBattleMons[ctx->atk].statStages[STAT_ATK] < MAX_STAT_STAGE)
            score += ctx->faster ? 9 : 6;
        break;
    case EFFECT_FIRST_TURN_ONLY: // Fake Out. Only reached on the first turn
        if (MoveHasAdditionalEffect(ctx->move, MOVE_EFFECT_FLINCH)
         && ctx->abilityDef != ABILITY_SHIELD_DUST
         && ctx->abilityDef != ABILITY_INNER_FOCUS)
            score += 9;
        break;
    default:
        break;
    }

    if (ctx->move == MOVE_RELIC_SONG && gBattleMons[ctx->atk].species == SPECIES_MELOETTA_ARIA)
        score += 10;
    else if (ctx->move == MOVE_METEOR_BEAM)
        score += 9;
    else if (ctx->move == MOVE_NUZZLE
          && AI_CanParalyze(ctx->atk, ctx->def, ctx->abilityDef, ctx->move, gAiLogicData->partnerMove))
        score += ScoreParalysis(ctx);

    return score;
}

static s32 ScoreCoaching(struct RnbContext *ctx)
{
    s32 score = 6;
    s32 atkStage = gBattleMons[ctx->def].statStages[STAT_ATK] - DEFAULT_STAT_STAGE;
    s32 defStage = gBattleMons[ctx->def].statStages[STAT_DEF] - DEFAULT_STAT_STAGE;

    if (ctx->abilityDef == ABILITY_CONTRARY)
        return RNB_USELESS;
    if (atkStage < 2)
        score += 1 - atkStage;
    if (defStage < 2)
        score += 1 - defStage;
    if (RNB_CHANCE(80))
        score += 1;
    return score;
}

static bool32 IsWeaknessPolicyTrigger(struct RnbContext *ctx)
{
    return gAiLogicData->holdEffects[ctx->def] == HOLD_EFFECT_WEAKNESS_POLICY
        && gAiLogicData->effectiveness[ctx->atk][ctx->def][ctx->slot] >= UQ_4_12(2.0)
        && gAiLogicData->simulatedDmg[ctx->atk][ctx->def][ctx->slot].maximum < gBattleMons[ctx->def].hp;
}

static bool32 IsRolePlayAbility(enum Ability ability)
{
    return ability == ABILITY_HUGE_POWER
        || ability == ABILITY_PURE_POWER
        || ability == ABILITY_PROTEAN
        || ability == ABILITY_TOUGH_CLAWS;
}

// ctx->def is the AI's own partner here. Moves without a rule are never aimed at it.
static s32 ScoreMoveOnPartner(struct RnbContext *ctx)
{
    enum Move partnerMove = gAiLogicData->partnerMove;

    if (ctx->move == MOVE_COACHING)
        return ScoreCoaching(ctx);

    switch (ctx->effect)
    {
    case EFFECT_HELPING_HAND:
        if (partnerMove != MOVE_NONE
         && (GetMoveEffect(partnerMove) == EFFECT_HELPING_HAND || IsBattleMoveStatus(partnerMove)))
            return RNB_USELESS;
        return 6;
    case EFFECT_ROLE_PLAY:
        return (IsRolePlayAbility(ctx->abilityDef) && !IsRolePlayAbility(ctx->abilityAtk)) ? 9 : RNB_USELESS;
    case EFFECT_FLING:
        if (ctx->itemAtk != HOLD_EFFECT_SPEED_UP)
            return RNB_USELESS;
        return IsWeaknessPolicyTrigger(ctx) ? 12 : 9;
    case EFFECT_HEAL_PULSE: // Not in the document
        return GetHealthPercentage(ctx->def) < 50 ? 7 : RNB_USELESS;
    default:
        break;
    }

    switch (ctx->move)
    {
    case MOVE_SHADOW_SNEAK:
    case MOVE_AQUA_JET:
    case MOVE_ICE_SHARD:
        return IsWeaknessPolicyTrigger(ctx) ? 12 : RNB_USELESS;
    default:
        return RNB_USELESS;
    }
}

s32 AI_RunAndBun(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move, s32 score)
{
    struct RnbContext ctx = {0};
    s32 points;

    ctx.atk = battlerAtk;
    ctx.def = battlerDef;
    ctx.partner = GetPartnerBattler(battlerAtk);
    ctx.hasPartner = HasPartner(battlerAtk);
    ctx.move = move;
    ctx.slot = gAiThinkingStruct->movesetIndex;
    ctx.effect = GetMoveEffect(move);
    ctx.abilityAtk = gAiLogicData->abilities[battlerAtk];
    ctx.abilityDef = gAiLogicData->abilities[battlerDef];
    ctx.itemAtk = gAiLogicData->holdEffects[battlerAtk];

    if (IsTargetingPartner(battlerAtk, battlerDef))
    {
        points = ScoreMoveOnPartner(&ctx);
        ADJUST_SCORE(points);
        return max(score, 0);
    }

    ctx.faster = AI_IsFaster(battlerAtk, battlerDef, MOVE_NONE, MOVE_NONE, DONT_CONSIDER_PRIORITY);
    ctx.firstTurn = IsBattlersFirstTurn(battlerAtk);
    ctx.foeDamage = RnbMaxDamage(battlerDef, battlerAtk);
    ctx.foeKills = FoeCanKnockOut(battlerDef, battlerAtk);
    ctx.foe2HKOs = ctx.foeDamage * 2 >= gBattleMons[battlerAtk].hp;

    if (AI_GetBattlerMoveTargetType(battlerAtk, move) == TARGET_ALLY)
        points = RNB_USELESS;
    else if (IsUselessMove(&ctx, move, ctx.slot))
        points = RNB_USELESS;
    else if (IsBattleMoveStatus(move))
        points = ScoreStatusMove(&ctx);
    else
        points = ScoreAttack(&ctx);

    ADJUST_SCORE(points);
    return max(score, 0);
}
