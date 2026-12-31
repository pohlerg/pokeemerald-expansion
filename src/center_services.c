#include "global.h"
#include "center_services.h"
#include "event_data.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/party_menu.h"

// Used by the helper in every Pokémon Center, see data/scripts/center_services.inc.

static struct Pokemon *GetChosenMon(void)
{
    return &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];
}

void CenterServiceCheckMon(void)
{
    struct Pokemon *mon = GetChosenMon();
    u32 i;

    if (GetMonData(mon, MON_DATA_IS_EGG))
    {
        gSpecialVar_Result = CENTER_SERVICE_MON_EGG;
        return;
    }

    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    StringGet_Nickname(gStringVar1);
    if (GetMonData(mon, MON_DATA_HP) == 0)
    {
        gSpecialVar_Result = CENTER_SERVICE_MON_FAINTED;
        return;
    }

    for (i = 0; i < NUM_STATS; i++)
    {
        if (GetMonData(mon, MON_DATA_HP_IV + i) != MAX_PER_STAT_IVS)
        {
            gSpecialVar_Result = CENTER_SERVICE_MON_OK;
            return;
        }
    }
    gSpecialVar_Result = CENTER_SERVICE_MON_PERFECT_IVS;
}

void CenterServiceMaxIVs(void)
{
    struct Pokemon *mon = GetChosenMon();
    u32 iv = MAX_PER_STAT_IVS;
    u32 i;

    for (i = 0; i < NUM_STATS; i++)
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);
    CalculateMonStats(mon);
}

// VAR_RESULT: the nature the player picked. Returns FALSE if the Pokémon already has it.
void CenterServiceSetNature(void)
{
    struct Pokemon *mon = GetChosenMon();
    u32 nature = gSpecialVar_Result;

    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    StringGet_Nickname(gStringVar1);
    StringCopy(gStringVar2, gNaturesInfo[nature].name);
    if (GetMonData(mon, MON_DATA_HIDDEN_NATURE) == nature)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
    CalculateMonStats(mon);
    gSpecialVar_Result = TRUE;
}
