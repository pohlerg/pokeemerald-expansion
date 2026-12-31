#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "caps.h"
#include "pokemon.h"
#include "constants/items.h"


// The cap is the number next to the first boss in this list who hasn't been beaten yet.
// Only the first four lines are final. The owner has not picked the later bosses, so Gym Badges stand in for them.
u32 GetLevelCapFromFlags(void)
{
    static const u16 sLevelCapFlagMap[][2] =
    {
        {FLAG_BEAT_ROUTE_103_BRIDGE_RIVAL, 8},
        {FLAG_BEAT_ROUTE_110_AQUA_ADMIN, 12},
        {FLAG_BADGE03_GET, 15}, // Wattson is the first gym
        {FLAG_BADGE01_GET, 19}, // Roxanne is the second
        {FLAG_BADGE02_GET, 26},
        {FLAG_BADGE04_GET, 33},
        {FLAG_BADGE05_GET, 37},
        {FLAG_BADGE06_GET, 42},
        {FLAG_BADGE07_GET, 45},
        {FLAG_BADGE08_GET, 49},
        {FLAG_IS_CHAMPION, 58}, // 53, 65 and 71 still need a boss
    };

    for (u32 i = 0; i < ARRAY_COUNT(sLevelCapFlagMap); i++)
    {
        if (!FlagGet(sLevelCapFlagMap[i][0]))
            return sLevelCapFlagMap[i][1];
    }

    return MAX_LEVEL;
}

u32 GetCurrentLevelCap(void)
{
    if (B_LEVEL_CAP_TYPE == LEVEL_CAP_FLAG_LIST)
        return GetLevelCapFromFlags();
    else if (B_LEVEL_CAP_TYPE == LEVEL_CAP_VARIABLE)
        return VarGet(B_LEVEL_CAP_VARIABLE);

    return MAX_LEVEL;
}

// Wild Pokémon stay at least 4 levels below the cap
u32 GetWildLevelCap(void)
{
    u32 levelCap = GetCurrentLevelCap();

    if (levelCap == MAX_LEVEL)
        return MAX_LEVEL;
    return levelCap - WILD_LEVELS_BELOW_CAP;
}

// Rare Candies are limited, so they can take a Pokémon one level past the cap. The Infinite Candy can't.
u32 GetCandyLevelCap(u32 item, u32 levelCap)
{
    if (item == ITEM_RARE_CANDY && levelCap < MAX_LEVEL)
        return levelCap + 1;
    return levelCap;
}

u32 GetSoftLevelCapExpValue(u32 level, u32 expValue)
{
    static const u32 sExpScalingDown[5] = { 4, 8, 16, 32, 64 };
    static const u32 sExpScalingUp[5]   = { 16, 8, 4, 2, 1 };

    u32 levelDifference;
    u32 currentLevelCap = GetCurrentLevelCap();

    if (B_EXP_CAP_TYPE == EXP_CAP_NONE)
        return expValue;

    if (level < currentLevelCap)
    {
        if (B_LEVEL_CAP_EXP_UP)
        {
            levelDifference = currentLevelCap - level;
            if (levelDifference > ARRAY_COUNT(sExpScalingUp) - 1)
                return expValue + (expValue / sExpScalingUp[ARRAY_COUNT(sExpScalingUp) - 1]);
            else
                return expValue + (expValue / sExpScalingUp[levelDifference]);
        }
        else
        {
            return expValue;
        }
    }
    else if (B_EXP_CAP_TYPE == EXP_CAP_HARD)
    {
        return 0;
    }
    else if (B_EXP_CAP_TYPE == EXP_CAP_SOFT)
    {
        levelDifference = level - currentLevelCap;
        if (levelDifference > ARRAY_COUNT(sExpScalingDown) - 1)
            return expValue / sExpScalingDown[ARRAY_COUNT(sExpScalingDown) - 1];
        else
            return expValue / sExpScalingDown[levelDifference];
    }
    else
    {
       return expValue;
    }
}

u32 GetCurrentEVCap(void)
{
    static const u16 sEvCapFlagMap[][2] = {
        // Define EV caps for each milestone
        {FLAG_BADGE01_GET, MAX_TOTAL_EVS *  1 / 17},
        {FLAG_BADGE02_GET, MAX_TOTAL_EVS *  3 / 17},
        {FLAG_BADGE03_GET, MAX_TOTAL_EVS *  5 / 17},
        {FLAG_BADGE04_GET, MAX_TOTAL_EVS *  7 / 17},
        {FLAG_BADGE05_GET, MAX_TOTAL_EVS *  9 / 17},
        {FLAG_BADGE06_GET, MAX_TOTAL_EVS * 11 / 17},
        {FLAG_BADGE07_GET, MAX_TOTAL_EVS * 13 / 17},
        {FLAG_BADGE08_GET, MAX_TOTAL_EVS * 15 / 17},
        {FLAG_IS_CHAMPION, MAX_TOTAL_EVS},
    };

    if (B_EV_CAP_TYPE == EV_CAP_FLAG_LIST)
    {
        for (u32 evCap = 0; evCap < ARRAY_COUNT(sEvCapFlagMap); evCap++)
        {
            if (!FlagGet(sEvCapFlagMap[evCap][0]))
                return sEvCapFlagMap[evCap][1];
        }
    }
    else if (B_EV_CAP_TYPE == EV_CAP_VARIABLE)
    {
        return VarGet(B_EV_CAP_VARIABLE);
    }
    else if (B_EV_CAP_TYPE == EV_CAP_NO_GAIN)
    {
        return 0;
    }

    return MAX_TOTAL_EVS;
}
