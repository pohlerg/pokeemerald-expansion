#include "global.h"
#include "care_package.h"
#include "item.h"
#include "constants/items.h"

// Given by the rival after the battle on the Route 103 bridge.
static const struct ItemSlot sCarePackageItems[] =
{
    {ITEM_RAWST_BERRY,  99},
    {ITEM_CHESTO_BERRY, 99},
    {ITEM_CHERI_BERRY,  99},
    {ITEM_ASPEAR_BERRY, 99},
    {ITEM_ORAN_BERRY,   99},
    {ITEM_SILK_SCARF,   1},
    {ITEM_MIRACLE_SEED, 1},
    {ITEM_MYSTIC_WATER, 1},
    {ITEM_CHARCOAL,     1},
};

void GiveCarePackage(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(sCarePackageItems); i++)
    {
        const struct ItemSlot *slot = &sCarePackageItems[i];

        if (!AddBagItem(slot->itemId, slot->quantity))
            AddPCItem(slot->itemId, slot->quantity);
    }
}
