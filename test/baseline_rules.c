#include "global.h"
#include "berry.h"
#include "care_package.h"
#include "center_services.h"
#include "config_changes.h"
#include "constants/berry.h"
#include "constants/items.h"
#include "battle.h"
#include "caps.h"
#include "battle_ai_main.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "data.h"
#include "event_data.h"
#include "field_move.h"
#include "field_player_avatar.h"
#include "item.h"
#include "malloc.h"
#include "move.h"
#include "pokemon.h"
#include "starter_choose.h"
#include "trainer_util.h"
#include "wild_encounter.h"
#include "constants/battle_ai.h"
#include "constants/item.h"
#include "constants/opponents.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("Baseline rules: randomly generated IVs are never below P_MIN_RANDOM_IV")
{
    struct Pokemon mon;
    u32 lowest = MAX_PER_STAT_IVS, highest = 0;

    for (u32 i = 0; i < 100; i++)
    {
        CreateRandomMonWithIVs(&mon, SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS);
        for (u32 stat = 0; stat < NUM_STATS; stat++)
        {
            u32 iv = GetMonData(&mon, MON_DATA_HP_IV + stat);
            lowest = min(lowest, iv);
            highest = max(highest, iv);
        }
    }
    EXPECT_EQ(lowest, P_MIN_RANDOM_IV);
    EXPECT_EQ(highest, MAX_PER_STAT_IVS);
}

TEST("Baseline rules: EVs always count as 0")
{
    struct Pokemon mon;
    u32 ev = 252;

    CreateRandomMonWithIVs(&mon, SPECIES_ZIGZAGOON, 50, MAX_PER_STAT_IVS);
    u32 attack = GetMonData(&mon, MON_DATA_ATK);
    SetMonData(&mon, MON_DATA_ATK_EV, &ev);
    CalculateMonStats(&mon);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK), attack);

    MonGainEVs(&mon, SPECIES_SNORLAX);
    EXPECT_EQ(GetMonEVCount(&mon), 0);
}

TEST("Baseline rules: Trainers' Pokemon have perfect IVs and no EVs")
{
    // Trainer 3 in trainer_control.party is written with 25-30 IVs and 252 EVs
    struct Pokemon *party = Alloc(sizeof(struct Pokemon) * PARTY_SIZE);

    CreateNPCTrainerPartyFromTrainer(party, GetTrainerStructFromId(3));
    for (u32 i = 0; i < 2; i++)
    {
        EXPECT_NE(GetMonData(&party[i], MON_DATA_SPECIES), SPECIES_NONE);
        for (u32 stat = 0; stat < NUM_STATS; stat++)
            EXPECT_EQ(GetMonData(&party[i], MON_DATA_HP_IV + stat), MAX_PER_STAT_IVS);
        EXPECT_EQ(GetMonEVCount(&party[i]), 0);
    }
    Free(party);
}

TEST("Baseline rules: held Berries come back after battle")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_ORAN_BERRY; }
    PARAMETRIZE { item = ITEM_FOCUS_SASH; }

    u32 none = ITEM_NONE;
    CreateRandomMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM, &item);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gPartiesCount[B_TRAINER_OPPONENT_A] = 0;
    gBattlersCount = 2;
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));

    SetItemsToRestoreAfterBattle(B_TRAINER_PLAYER, 0);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM, &none);
    TryRestoreHeldItems();
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), item);

    Free(gBattleStruct);
    gBattleStruct = NULL;
}

TEST("Baseline rules: HM field moves only need the HM in the Bag")
{
    CreateRandomMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS);

    EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_CUT), FALSE);
    RUN_OVERWORLD_SCRIPT( checkfieldmove FIELD_MOVE_CUT, TRUE; );
    EXPECT_EQ(gSpecialVar_Result, PARTY_SIZE);
    EXPECT_EQ(PartyHasMonWithSurf(), FALSE);

    RUN_OVERWORLD_SCRIPT( additem ITEM_HM01; additem ITEM_HM03; );
    EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_CUT), TRUE);
    EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_FLY), FALSE);
    RUN_OVERWORLD_SCRIPT( checkfieldmove FIELD_MOVE_CUT, TRUE; );
    EXPECT_EQ(gSpecialVar_Result, 0);
    EXPECT_EQ(PartyHasMonWithSurf(), TRUE);
}

TEST("Baseline rules: Infinite Repel blocks weaker wild Pokemon until switched off")
{
    CreateRandomMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_ZIGZAGOON, 10, USE_RANDOM_IVS);

    EXPECT_EQ(IsWildLevelAllowedByRepel(5), TRUE);
    FlagSet(FLAG_INFINITE_REPEL);
    for (u32 i = 0; i < 300; i++)
        EXPECT_EQ(UpdateRepelCounter(), FALSE);
    EXPECT_EQ(IsWildLevelAllowedByRepel(5), FALSE);
    EXPECT_EQ(IsWildLevelAllowedByRepel(10), TRUE);
    FlagClear(FLAG_INFINITE_REPEL);
    EXPECT_EQ(IsWildLevelAllowedByRepel(5), TRUE);
}

TEST("Baseline rules: TMs and infinite items are not used up")
{
    EXPECT(GetItemImportance(ITEM_TM01));
    EXPECT(GetItemImportance(ITEM_INFINITE_CANDY));
    EXPECT(GetItemImportance(ITEM_INFINITE_REPEL));
}

TEST("Baseline rules: only one-hit KO moves can be inaccurate")
{
    EXPECT_EQ(GetMoveAccuracy(MOVE_ROCK_THROW), 100);
    EXPECT_EQ(GetMoveAccuracy(MOVE_HYPNOSIS), 100);
    EXPECT_EQ(GetMoveAccuracy(MOVE_SWIFT), 0); // Never misses
    for (enum Move move = MOVE_NONE + 1; move < MOVES_COUNT; move++)
    {
        if (GetMoveEffect(move) == EFFECT_OHKO)
            continue;
        EXPECT(GetMoveAccuracy(move) == 0 || GetMoveAccuracy(move) >= 100);
        EXPECT(!MoveHas50AccuracyInSun(move));
    }
}

TEST("Baseline rules: starters are Chespin, Cyndaquil and Piplup with their custom abilities")
{
    EXPECT_EQ(GetStarterPokemon(0), SPECIES_CHESPIN);
    EXPECT_EQ(GetStarterPokemon(1), SPECIES_CYNDAQUIL);
    EXPECT_EQ(GetStarterPokemon(2), SPECIES_PIPLUP);
    for (u32 slot = 0; slot < 2; slot++)
    {
        EXPECT_EQ(GetAbilityBySpecies(SPECIES_CHESPIN, slot), ABILITY_BATTLE_ARMOR);
        EXPECT_EQ(GetAbilityBySpecies(SPECIES_CYNDAQUIL, slot), ABILITY_ADAPTABILITY);
        EXPECT_EQ(GetAbilityBySpecies(SPECIES_PIPLUP, slot), ABILITY_CLEAR_BODY);
    }
}

TEST("Baseline rules: Every normal trainer uses the Run & Bun AI")
{
    static const u16 trainers[] = { TRAINER_MAY_ROUTE_103_BRIDGE_TREECKO, TRAINER_ROXANNE_1 };
    u32 savedFlags = gBattleTypeFlags;
    u32 savedOpponent = TRAINER_BATTLE_PARAM.opponentA;
    bool32 allMatch = TRUE;

    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    for (u32 i = 0; i < ARRAY_COUNT(trainers); i++)
    {
        TRAINER_BATTLE_PARAM.opponentA = trainers[i];
        if (GetAiFlags(trainers[i], B_BATTLER_1) != AI_FLAG_RUN_AND_BUN_TRAINER)
            allMatch = FALSE;
    }
    gBattleTypeFlags = savedFlags;
    TRAINER_BATTLE_PARAM.opponentA = savedOpponent;

    EXPECT(allMatch);
}

TEST("Baseline rules: The level cap is 8, then 12 after the bridge boss and 15 after the Aqua Admin")
{
    FlagClear(FLAG_BEAT_ROUTE_103_BRIDGE_RIVAL);
    FlagClear(FLAG_BEAT_ROUTE_110_AQUA_ADMIN);
    EXPECT_EQ(GetLevelCapFromFlags(), 8);
    FlagSet(FLAG_BEAT_ROUTE_103_BRIDGE_RIVAL);
    EXPECT_EQ(GetLevelCapFromFlags(), 12);
    FlagSet(FLAG_BEAT_ROUTE_110_AQUA_ADMIN);
    EXPECT_EQ(GetLevelCapFromFlags(), 15);
    FlagSet(FLAG_BADGE03_GET); // Wattson
    EXPECT_EQ(GetLevelCapFromFlags(), 20);
    FlagSet(FLAG_BADGE01_GET); // Roxanne
    EXPECT_EQ(GetLevelCapFromFlags(), 26);
}

TEST("Baseline rules: Only Rare Candy goes one level past the cap")
{
    EXPECT_EQ(GetCandyLevelCap(ITEM_RARE_CANDY, 9), 10);
    EXPECT_EQ(GetCandyLevelCap(ITEM_INFINITE_CANDY, 9), 9);
    EXPECT_EQ(GetCandyLevelCap(ITEM_EXP_CANDY_XL, 9), 9);
    EXPECT_EQ(GetCandyLevelCap(ITEM_RARE_CANDY, MAX_LEVEL), MAX_LEVEL);
}

TEST("Baseline rules: The care package gives 99 of five Berries and one of each battle item")
{
    ClearBag();
    GiveCarePackage();
    EXPECT(CheckBagHasItem(ITEM_CHERI_BERRY, 99));
    EXPECT(CheckBagHasItem(ITEM_ORAN_BERRY, 99));
    EXPECT(!CheckBagHasItem(ITEM_LUM_BERRY, 1));
    EXPECT(CheckBagHasItem(ITEM_SILK_SCARF, 1));
    EXPECT(CheckBagHasItem(ITEM_CHARCOAL, 1));
    EXPECT(!CheckBagHasItem(ITEM_CHARCOAL, 2));
    ClearBag();
}

TEST("Baseline rules: Picking a Berry tree gives 50 Berries")
{
    ClearBag();
    gSelectedObjectEvent = 0;
    gObjectEvents[0].trainerRange_berryTreeId = BERRY_TREE_ROUTE_102_ORAN;
    gSaveBlock1Ptr->berryTrees[BERRY_TREE_ROUTE_102_ORAN].berry = ItemIdToBerryType(ITEM_ORAN_BERRY);
    gSaveBlock1Ptr->berryTrees[BERRY_TREE_ROUTE_102_ORAN].stage = BERRY_STAGE_BERRIES;
    gSaveBlock1Ptr->berryTrees[BERRY_TREE_ROUTE_102_ORAN].berryYield = 2;
    ObjectEventInteractionPickBerryTree();
    EXPECT(CheckBagHasItem(ITEM_ORAN_BERRY, 50));
    EXPECT(!CheckBagHasItem(ITEM_ORAN_BERRY, 51));
    ClearBag();
}

TEST("Baseline rules: Poke Balls cost 50")
{
    EXPECT_EQ(GetItemPrice(ITEM_POKE_BALL), 50);
}

TEST("Baseline rules: Status moves of trainers' Pokémon have at most B_TRAINER_STATUS_MOVE_PP PP")
{
    struct Pokemon *party = Alloc(PARTY_SIZE * sizeof(struct Pokemon));

    CreateNPCTrainerPartyFromTrainer(party, GetTrainerStructFromId(3));
    EXPECT_EQ(GetMonData(&party[0], MON_DATA_MOVE1), MOVE_AIR_SLASH);
    EXPECT_EQ(GetMonData(&party[0], MON_DATA_PP1), GetMovePP(MOVE_AIR_SLASH));
    EXPECT_EQ(GetMonData(&party[0], MON_DATA_MOVE2), MOVE_BARRIER);
    EXPECT_EQ(GetMonData(&party[0], MON_DATA_PP2), 3);
    Free(party);
}

TEST("Baseline rules: Status moves have at most 4 PP, even with PP Ups")
{
    SetConfig(CONFIG_B_STATUS_MOVE_MAX_PP, 4);
    EXPECT_EQ(GetMovePP(MOVE_GROWL), 4);
    EXPECT_EQ(CalculatePPWithBonus(MOVE_GROWL, 0xFF, 0), 4);
    EXPECT_EQ(GetMovePP(MOVE_TACKLE), 35);
    EXPECT_EQ(CalculatePPWithBonus(MOVE_TACKLE, 0xFF, 0), 56);
}

TEST("Baseline rules: The Pokémon Center helper changes natures and maximizes IVs")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 attack;

    CreateMon(mon, SPECIES_WOBBUFFET, 50, 0, OTID_STRUCT_PLAYER_ID);
    gSpecialVar_0x8004 = 0;
    CenterServiceMaxIVs();
    CenterServiceCheckMon();
    EXPECT_EQ(gSpecialVar_Result, CENTER_SERVICE_MON_PERFECT_IVS);
    for (u32 i = 0; i < NUM_STATS; i++)
        EXPECT_EQ(GetMonData(mon, MON_DATA_HP_IV + i), 31);

    gSpecialVar_Result = NATURE_HARDY;
    CenterServiceSetNature();
    attack = GetMonData(mon, MON_DATA_ATK);
    gSpecialVar_Result = NATURE_ADAMANT;
    CenterServiceSetNature();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(GetMonData(mon, MON_DATA_ATK), attack * 110 / 100);
    gSpecialVar_Result = NATURE_ADAMANT;
    CenterServiceSetNature();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
}
