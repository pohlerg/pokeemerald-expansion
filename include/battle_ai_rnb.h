#ifndef GUARD_BATTLE_AI_RNB_H
#define GUARD_BATTLE_AI_RNB_H

// Trainer AI modelled on the AI of Pokemon Run & Bun 1.07. See src/battle_ai_rnb.c.

s32 AI_RunAndBun(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move, s32 score);
u32 RnbMaxDamage(enum BattlerId battlerAtk, enum BattlerId battlerDef);

#endif // GUARD_BATTLE_AI_RNB_H
