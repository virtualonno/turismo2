#ifndef BATTLE_PROGRESS_H
#define BATTLE_PROGRESS_H

struct BattleProgress;

#ifdef __cplusplus
extern "C" {
#endif

void battle_progress_init(struct BattleProgress *prog);
void battle_progress_update(struct BattleProgress *prog, int remaining);
void battle_progress_draw(struct BattleProgress *prog, void *ot);

#ifdef __cplusplus
}
#endif

#endif
