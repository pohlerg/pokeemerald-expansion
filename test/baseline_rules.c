#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "event_data.h"
#include "field_move.h"
#include "field_player_avatar.h"
#include "item.h"
#include "malloc.h"
#include "move.h"
#include "pokemon.h"
#include "wild_encounter.h"
#include "constants/item.h"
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
