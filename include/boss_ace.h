#ifndef GUARD_BOSS_ACE_H
#define GUARD_BOSS_ACE_H

struct ScriptContext;

bool32 IsBossAceTemplate(const struct ObjectEventTemplate *template);
void SetBossAceGraphics(struct ObjectEventTemplate *template);
void BossAce_ApplyMovement(u32 bossLocalId, const u8 *movementScript);
void BossAce_Add(u32 bossLocalId);
void BossAce_Remove(u32 bossLocalId);
void BossAce_MoveTemplate(u32 bossLocalId, s32 x, s32 y);
void BossAce_MoveObject(u32 bossLocalId, s32 x, s32 y);
void BossAce_CopyCoordsToTemplate(u32 bossLocalId);
void BossAce_CryAndBufferName(struct ScriptContext *ctx);

#endif // GUARD_BOSS_ACE_H
