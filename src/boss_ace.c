#include "global.h"
#include "boss_ace.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "pokemon.h"
#include "script.h"
#include "script_movement.h"
#include "sound.h"
#include "string_util.h"
#include "constants/boss_ace.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/opponents.h"

// Every boss has their ace next to them on the map. In map.json the ace is the object right after its boss, with
//   graphics_id  OBJ_EVENT_GFX_BOSS_ACE
//   script       BossAce_EventScript
//   trainer_sight_or_berry_tree_id  the boss's TRAINER_ constant, or a BOSS_ACE_RIVAL_ one
// The species is the highest level Pokémon of that team (the last one if several are equal), so it follows trainers.party.
// The ace copies what scripts do to its boss: walking, being placed, added and removed.

extern const u8 BossAce_EventScript[];

#define RIVAL_TEAMS(place)                                                                         \
{                                                                                                  \
    [MALE]   = {TRAINER_MAY_##place##_TREECKO, TRAINER_MAY_##place##_TORCHIC, TRAINER_MAY_##place##_MUDKIP},             \
    [FEMALE] = {TRAINER_BRENDAN_##place##_TREECKO, TRAINER_BRENDAN_##place##_TORCHIC, TRAINER_BRENDAN_##place##_MUDKIP}, \
}

// Indexed by the player's gender and VAR_STARTER_MON
static const u16 sRivalTeams[BOSS_ACE_RIVAL_COUNT][GENDER_COUNT][3] =
{
    [BOSS_ACE_RIVAL_ROUTE_103_BRIDGE - BOSS_ACE_RIVAL_START] = RIVAL_TEAMS(ROUTE_103_BRIDGE),
    [BOSS_ACE_RIVAL_RUSTBORO - BOSS_ACE_RIVAL_START]         = RIVAL_TEAMS(RUSTBORO),
    [BOSS_ACE_RIVAL_ROUTE_119 - BOSS_ACE_RIVAL_START]        = RIVAL_TEAMS(ROUTE_119),
    [BOSS_ACE_RIVAL_LILYCOVE - BOSS_ACE_RIVAL_START]         = RIVAL_TEAMS(LILYCOVE),
};

bool32 IsBossAceTemplate(const struct ObjectEventTemplate *template)
{
    return template->kind == OBJ_KIND_NORMAL && template->script == BossAce_EventScript;
}

static u32 GetBossTrainerId(u32 id)
{
    u32 starter = VarGet(VAR_STARTER_MON);

    if (id < BOSS_ACE_RIVAL_START)
        return id;
    id -= BOSS_ACE_RIVAL_START;
    if (id >= BOSS_ACE_RIVAL_COUNT || starter >= 3)
        return TRAINER_NONE;
    return sRivalTeams[id][gSaveBlock2Ptr->playerGender][starter];
}

static enum Species GetAceSpecies(u32 trainerId)
{
    enum Species species = SPECIES_NONE;
    u32 level = 0;

    if (trainerId == TRAINER_NONE || trainerId >= TRAINERS_COUNT)
        return SPECIES_NONE;

    const struct TrainerMon *party = GetTrainerPartyFromId(trainerId);
    for (u32 i = 0; i < GetTrainerPartySizeFromId(trainerId); i++)
    {
        if (party[i].lvl >= level)
        {
            level = party[i].lvl;
            species = party[i].species;
        }
    }
    return species;
}

void SetBossAceGraphics(struct ObjectEventTemplate *template)
{
    template->graphicsId = OBJ_EVENT_MON + GetAceSpecies(GetBossTrainerId(template->trainerRange_berryTreeId));
    template->trainerRange_berryTreeId = 0; // For Pokémon objects this field would be read as a variable
}

static struct ObjectEventTemplate *GetTemplate(u32 localId)
{
    for (u32 i = 0; i < gMapHeader.events->objectEventCount; i++)
    {
        if (gSaveBlock1Ptr->objectEventTemplates[i].localId == localId)
            return &gSaveBlock1Ptr->objectEventTemplates[i];
    }
    return NULL;
}

// Returns NULL if this object has no ace
static struct ObjectEventTemplate *GetAceTemplate(u32 bossLocalId)
{
    struct ObjectEventTemplate *template;

    if (bossLocalId == LOCALID_NONE || bossLocalId >= OBJECT_EVENT_TEMPLATES_COUNT)
        return NULL;
    template = GetTemplate(bossLocalId + 1);
    if (template == NULL || !IsBossAceTemplate(template))
        return NULL;
    return template;
}

static struct ObjectEvent *GetObject(u32 localId)
{
    u8 objectEventId;

    if (TryGetObjectEventIdByLocalIdAndMap(localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, &objectEventId))
        return NULL;
    return &gObjectEvents[objectEventId];
}

static bool32 MovementHasSteps(const u8 *script)
{
    for (; *script != MOVEMENT_ACTION_STEP_END; script++)
    {
        if ((*script >= MOVEMENT_ACTION_WALK_SLOW_DOWN && *script <= MOVEMENT_ACTION_JUMP_2_RIGHT)
         || (*script >= MOVEMENT_ACTION_WALK_FAST_DOWN && *script <= MOVEMENT_ACTION_WALK_FAST_RIGHT)
         || (*script >= MOVEMENT_ACTION_WALK_FASTER_DOWN && *script <= MOVEMENT_ACTION_WALK_FASTER_RIGHT))
            return TRUE;
    }
    return FALSE;
}

void BossAce_ApplyMovement(u32 bossLocalId, const u8 *movementScript)
{
    struct ObjectEventTemplate *template = GetAceTemplate(bossLocalId);
    struct ObjectEvent *ace;

    if (template == NULL || !MovementHasSteps(movementScript) || (ace = GetObject(template->localId)) == NULL)
        return;
    ClearObjectEventMovement(ace, &gSprites[ace->spriteId]);
    gSprites[ace->spriteId].animCmdIndex = 0;
    ace->directionOverwrite = DIR_NONE;
    ScriptMovement_StartObjectMovementScript(template->localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, movementScript);
}

void BossAce_Add(u32 bossLocalId)
{
    struct ObjectEventTemplate *template = GetAceTemplate(bossLocalId);

    if (template != NULL && GetObject(template->localId) == NULL)
        TrySpawnObjectEvent(template->localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
}

void BossAce_Remove(u32 bossLocalId)
{
    struct ObjectEventTemplate *template = GetAceTemplate(bossLocalId);

    if (template != NULL)
        RemoveObjectEventByLocalIdAndMap(template->localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
}

// These two keep the distance between the boss and the ace, so they must run before the boss itself is moved
void BossAce_MoveTemplate(u32 bossLocalId, s32 x, s32 y)
{
    struct ObjectEventTemplate *ace = GetAceTemplate(bossLocalId);
    struct ObjectEventTemplate *boss = GetTemplate(bossLocalId);

    if (ace == NULL || boss == NULL)
        return;
    ace->x += x - boss->x;
    ace->y += y - boss->y;
}

void BossAce_MoveObject(u32 bossLocalId, s32 x, s32 y)
{
    struct ObjectEventTemplate *template = GetAceTemplate(bossLocalId);
    struct ObjectEvent *boss, *ace;

    if (template == NULL || (boss = GetObject(bossLocalId)) == NULL || (ace = GetObject(template->localId)) == NULL)
        return;
    x += ace->currentCoords.x - boss->currentCoords.x;
    y += ace->currentCoords.y - boss->currentCoords.y;
    TryMoveObjectEventToMapCoords(template->localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, x, y);
}

void BossAce_CopyCoordsToTemplate(u32 bossLocalId)
{
    struct ObjectEventTemplate *template = GetAceTemplate(bossLocalId);

    if (template != NULL)
        TryOverrideObjectEventTemplateCoords(template->localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
}

void BossAce_CryAndBufferName(struct ScriptContext *ctx)
{
    struct ObjectEvent *ace = GetObject(gSpecialVar_LastTalked);
    enum Species species = (ace == NULL) ? SPECIES_NONE : (ace->graphicsId & OBJ_EVENT_MON_SPECIES_MASK);

    StringCopy(gStringVar1, GetSpeciesName(species));
    if (species != SPECIES_NONE)
        PlayCry_Script(species, CRY_MODE_NORMAL);
}
