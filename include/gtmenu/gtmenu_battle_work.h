#ifndef GTMENU_BATTLE_WORK_H
#define GTMENU_BATTLE_WORK_H

struct BattleEntry {
    unsigned char power_tens;
    unsigned short key;
    short flags;
};

struct BattleWork {
    struct BattleEntry entries[1500];
    short cur_step;
    short total_steps;
    short slots[1500];
};

#endif
