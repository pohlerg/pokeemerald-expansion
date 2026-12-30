#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "test/battle.h"

// The numbers are the scores from the "Pokemon Run and Bun (1.07) AI document", on top of AI_SCORE_DEFAULT.
#define RNB(points) (AI_SCORE_DEFAULT + (points))

AI_SINGLE_BATTLE_TEST("Run and Bun AI: a kill is worth +6 when faster or tied and +3 when slower")
{
    u32 speed, kill;
    PARAMETRIZE { speed = 10; kill = 12; }
    PARAMETRIZE { speed = 5;  kill = 12; } // Speed tie
    PARAMETRIZE { speed = 1;  kill = 9; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(5); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(5); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(speed); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponent, MOVE_SCRATCH, RNB(kill));
            SCORE_EQ_VAL(opponent, MOVE_CELEBRATE, RNB(-20));
            EXPECT_MOVE(opponent, MOVE_SCRATCH);
            SEND_OUT(player, 1);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: every killing move counts as the highest damaging move")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(1); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); Moves(MOVE_SCRATCH, MOVE_MEGA_KICK, MOVE_WATER_GUN); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponent, MOVE_SCRATCH, RNB(12));
            SCORE_EQ_VAL(opponent, MOVE_MEGA_KICK, RNB(12));
            SCORE_EQ_VAL(opponent, MOVE_WATER_GUN, RNB(12));
            SEND_OUT(player, 1);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: the highest damaging move ties with a status move")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_SCRATCH, MOVE_GROWL); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponent, MOVE_MEGA_KICK, RNB(6));
            SCORE_EQ_VAL(opponent, MOVE_GROWL, RNB(6));
            SCORE_EQ_VAL(opponent, MOVE_SCRATCH, RNB(0));
            EXPECT_MOVES(opponent, MOVE_MEGA_KICK, MOVE_GROWL);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: the highest damaging move gets +8 instead of +6 20% of the time")
{
    PASSES_RANDOMLY(20, 100, RNG_AI_RNB_HIGHEST_DAMAGE);
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_CELEBRATE); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_MEGA_KICK, RNB(8)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: priority moves get +11 when it is slower and about to faint")
{
    u32 speed, points;
    PARAMETRIZE { speed = 1;  points = 11; }
    PARAMETRIZE { speed = 10; points = 0; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(5); Moves(MOVE_MEGA_KICK); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(speed); Moves(MOVE_MEGA_KICK, MOVE_QUICK_ATTACK); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponent, MOVE_QUICK_ATTACK, RNB(points));
            EXPECT_MOVE(opponent, points ? MOVE_QUICK_ATTACK : MOVE_MEGA_KICK);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: never sets up if the player can knock it out")
{
    enum Move move;
    u32 hp;
    s32 points;
    PARAMETRIZE { move = MOVE_DRAGON_DANCE;   hp = 1;   points = -20; }
    PARAMETRIZE { move = MOVE_IRON_DEFENSE;   hp = 1;   points = -20; }
    PARAMETRIZE { move = MOVE_NASTY_PLOT;     hp = 1;   points = -20; }
    PARAMETRIZE { move = MOVE_POWER_UP_PUNCH; hp = 1;   points = -20; }
    PARAMETRIZE { move = MOVE_DRAGON_DANCE;   hp = 400; points = 6; }
    PARAMETRIZE { move = MOVE_IRON_DEFENSE;   hp = 400; points = 6; }
    PARAMETRIZE { move = MOVE_NASTY_PLOT;     hp = 400; points = 8; } // Faster and not knocked out in three hits
    PARAMETRIZE { move = MOVE_POWER_UP_PUNCH; hp = 400; points = 0; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(hp); MaxHP(400); Speed(5); Moves(MOVE_MEGA_KICK, move); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, move, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Unaware stops setup, except for Swords Dance")
{
    enum Move move;
    s32 points;
    PARAMETRIZE { move = MOVE_DRAGON_DANCE; points = -20; }
    PARAMETRIZE { move = MOVE_SWORDS_DANCE; points = 6; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_QUAGSIRE) { Ability(ABILITY_UNAWARE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, move); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, move, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: setup gets +3 against a sleeping target and -5 when slower and 2HKO'd")
{
    u32 status, hp, speed;
    s32 points;
    PARAMETRIZE { status = STATUS1_SLEEP_TURN(3); hp = 400; speed = 10; points = 9; }
    PARAMETRIZE { status = STATUS1_NONE;          hp = 400; speed = 1;  points = 6; }
    PARAMETRIZE { status = STATUS1_NONE;          hp = 40;  speed = 1;  points = 1; }
    PARAMETRIZE { status = STATUS1_NONE;          hp = 40;  speed = 10; points = 6; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Level(100); Attack(100); Speed(5); Status1(status); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Defense(120); HP(hp); MaxHP(400); Speed(speed); Moves(MOVE_MEGA_KICK, MOVE_SWORDS_DANCE); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_SWORDS_DANCE, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Agility is only used when slower")
{
    u32 speed;
    s32 points;
    PARAMETRIZE { speed = 1;  points = 7; }
    PARAMETRIZE { speed = 10; points = -20; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(5); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(speed); Moves(MOVE_MEGA_KICK, MOVE_AGILITY); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_AGILITY, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Stealth Rock gets +9 75% of the time on the first turn and is never repeated")
{
    PASSES_RANDOMLY(75, 100, RNG_AI_RNB_CHANCE);
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_STEALTH_ROCK); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_STEALTH_ROCK, RNB(9)); EXPECT_MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SCORE_EQ_VAL(opponent, MOVE_STEALTH_ROCK, RNB(-20)); EXPECT_MOVE(opponent, MOVE_MEGA_KICK); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Speed-lowering attacks get +6 when slower and +5 otherwise")
{
    u32 speed;
    s32 points;
    enum Ability ability;
    PARAMETRIZE { speed = 1;  ability = ABILITY_LIMBER;     points = 6; }
    PARAMETRIZE { speed = 10; ability = ABILITY_LIMBER;     points = 5; }
    PARAMETRIZE { speed = 1;  ability = ABILITY_CLEAR_BODY; points = 5; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_PERSIAN) { Ability(ability); Speed(5); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(speed); Moves(MOVE_MEGA_KICK, MOVE_ICY_WIND); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_ICY_WIND, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: healing moves by remaining HP")
{
    u32 hp, speed;
    s32 points;
    PARAMETRIZE { hp = 400; speed = 10; points = -20; }
    PARAMETRIZE { hp = 350; speed = 10; points = -6; }
    PARAMETRIZE { hp = 300; speed = 10; points = 5; }
    PARAMETRIZE { hp = 150; speed = 10; points = 7; }
    PARAMETRIZE { hp = 300; speed = 1;  points = 5; }
    PARAMETRIZE { hp = 190; speed = 1;  points = 7; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(5); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(hp); MaxHP(400); Speed(speed); Moves(MOVE_MEGA_KICK, MOVE_RECOVER); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_RECOVER, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Focus Energy is never used into Battle Armor")
{
    enum Ability ability;
    s32 points;
    PARAMETRIZE { ability = ABILITY_BATTLE_ARMOR; points = -20; }
    PARAMETRIZE { ability = ABILITY_WEAK_ARMOR;   points = 6; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_KABUTOPS) { Ability(ability); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_FOCUS_ENERGY); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_FOCUS_ENERGY, RNB(points)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Fake Out is used on the first turn only")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_FAKE_OUT); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_FAKE_OUT, RNB(9)); EXPECT_MOVE(opponent, MOVE_FAKE_OUT); }
        TURN { SCORE_EQ_VAL(opponent, MOVE_FAKE_OUT, RNB(-20)); EXPECT_MOVE(opponent, MOVE_MEGA_KICK); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: does not use status moves that cannot work")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_THUNDER_WAVE; }
    PARAMETRIZE { move = MOVE_TOXIC; }
    PARAMETRIZE { move = MOVE_WILL_O_WISP; }
    PARAMETRIZE { move = MOVE_HYPNOSIS; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Status1(STATUS1_PARALYSIS); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, move); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, move, RNB(-20)); EXPECT_MOVE(opponent, MOVE_MEGA_KICK); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: Will-O-Wisp gets +1 against physical attackers 37% of the time")
{
    PASSES_RANDOMLY(37, 100, RNG_AI_RNB_CHANCE);
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MEGA_KICK, MOVE_WILL_O_WISP); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponent, MOVE_WILL_O_WISP, RNB(7)); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: knows abilities, but not items it has not seen")
{
    enum Item item;
    enum Ability ability;
    s32 points;
    PARAMETRIZE { item = ITEM_NONE;       ability = ABILITY_ROCK_HEAD; points = 12; }
    PARAMETRIZE { item = ITEM_FOCUS_SASH; ability = ABILITY_ROCK_HEAD; points = 12; }
    PARAMETRIZE { item = ITEM_NONE;       ability = ABILITY_STURDY;    points = 6; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_GEODUDE) { Level(5); HP(10); MaxHP(10); Speed(1); Item(item); Ability(ability); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); Moves(MOVE_WATERFALL); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponent, MOVE_WATERFALL, RNB(points));
            if (item == ITEM_NONE && ability != ABILITY_STURDY)
                SEND_OUT(player, 1);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: sends out the best scoring Pokemon after a knock out")
{
    // The player's Wobbuffet has 100 HP and Speed 50.
    u32 second = 0, expected = 0;
    PARAMETRIZE { second = 0; expected = 2; } // Fast knock out beats a slow one
    PARAMETRIZE { second = 1; expected = 2; } // Slow knock out beats winning the damage race
    PARAMETRIZE { second = 2; expected = 2; } // Faster beats nothing special
    PARAMETRIZE { second = 3; expected = 1; } // Ties go to the first in the party
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { HP(100); MaxHP(100); Speed(50); Attack(100); Defense(100); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(1); Moves(MOVE_CELEBRATE); }
        switch (second)
        {
        case 0:
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(10);  Attack(999); Defense(100); Moves(MOVE_MEGA_KICK); }
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(100); Attack(999); Defense(100); Moves(MOVE_MEGA_KICK); }
            break;
        case 1:
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(100); Attack(60);  Defense(100); Moves(MOVE_SCRATCH); }
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(10);  Attack(999); Defense(100); Moves(MOVE_MEGA_KICK); }
            break;
        case 2:
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(10);  Defense(100); Moves(MOVE_CELEBRATE); }
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(100); Defense(100); Moves(MOVE_CELEBRATE); }
            break;
        case 3:
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(100); Attack(999); Defense(100); Moves(MOVE_MEGA_KICK); }
            OPPONENT(SPECIES_WOOPER) { HP(300); MaxHP(300); Speed(200); Attack(999); Defense(100); Moves(MOVE_MEGA_KICK); }
            break;
        }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); EXPECT_SEND_OUT(opponent, expected); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: switches 50% of the time when all its moves are useless")
{
    PASSES_RANDOMLY(50, 100, RNG_AI_RNB_SWITCH);
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_GASTLY) { Speed(5); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); Moves(MOVE_WATER_GUN); }
    } WHEN {
        TURN { EXPECT_SWITCH(opponent, 1); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: stays in when hurt, or when nobody can safely switch in")
{
    u32 hp, benchHp;
    PARAMETRIZE { hp = 199; benchHp = 400; } // Below 50%
    PARAMETRIZE { hp = 400; benchHp = 1; }   // The teammate would be knocked out
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_GASTLY) { Speed(5); Moves(MOVE_WATER_GUN); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(hp); MaxHP(400); Speed(1); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(benchHp); MaxHP(400); Speed(1); Moves(MOVE_WATER_GUN); }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: does not switch just because of a bad matchup")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_KYOGRE) { Speed(50); Moves(MOVE_SURF); }
        OPPONENT(SPECIES_NUMEL) { Speed(1); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_VAPOREON) { Speed(1); Ability(ABILITY_WATER_ABSORB); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); EXPECT_MOVE(opponent, MOVE_SCRATCH); EXPECT_SEND_OUT(opponent, 1); }
    }
}

AI_SINGLE_BATTLE_TEST("Run and Bun AI: leaves on the last turn of Perish Song")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_PERISH_SONG, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_PERISH_SONG); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_SWITCH(opponent, 1); }
    }
}

AI_DOUBLE_BATTLE_TEST("Run and Bun AI: Earthquake considers the partner")
{
    enum Species species;
    s32 points;
    PARAMETRIZE { species = SPECIES_PIDGEY;    points = 6 + 2; }
    PARAMETRIZE { species = SPECIES_PIKACHU;   points = 6 - 10; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; points = 6 - 3; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_NIDOQUEEN) { Moves(MOVE_EARTHQUAKE); }
        OPPONENT(species) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { SCORE_EQ_VAL(opponentLeft, MOVE_EARTHQUAKE, RNB(points), target:playerLeft); }
    }
}

AI_DOUBLE_BATTLE_TEST("Run and Bun AI: Helping Hand is used when the partner attacks, and attacks never target the partner")
{
    enum Move partnerMove;
    s32 points;
    PARAMETRIZE { partnerMove = MOVE_MEGA_KICK; points = 6; }
    PARAMETRIZE { partnerMove = MOVE_GROWL;     points = -20; }
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH, MOVE_HELPING_HAND); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Moves(partnerMove); }
    } WHEN {
        TURN {
            SCORE_EQ_VAL(opponentLeft, MOVE_HELPING_HAND, RNB(points), target:opponentRight);
            SCORE_EQ_VAL(opponentLeft, MOVE_SCRATCH, RNB(-20), target:opponentRight);
        }
    }
}

AI_DOUBLE_BATTLE_TEST("Run and Bun AI: never chooses to switch in double battles")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        PLAYER(SPECIES_GASTLY) { Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_GASTLY) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_WATER_GUN); }
    } WHEN {
        TURN { EXPECT_MOVE(opponentLeft, MOVE_SCRATCH); EXPECT_MOVE(opponentRight, MOVE_SCRATCH); }
    }
}

AI_DOUBLE_BATTLE_TEST("Run and Bun AI: thinks as quickly as the smart trainer AI")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_RUN_AND_BUN_TRAINER);
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            PLAYER(SPECIES_ZIGZAGOON) { Moves(MOVE_CELEBRATE, MOVE_BELLY_DRUM, MOVE_FLAIL, MOVE_FLING); }
            OPPONENT(SPECIES_ZIGZAGOON) { Moves(MOVE_DOUBLE_EDGE, MOVE_BELLY_DRUM, MOVE_FLAIL, MOVE_FLING); }
        }
    } WHEN {
        TURN { }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 18); // AI_FRAME_CEILING_DOUBLES_SMART_TRAINER
    }
}
