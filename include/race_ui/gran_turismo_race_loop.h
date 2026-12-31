#ifndef GRAN_TURISMO_RACE_LOOP_H
#define GRAN_TURISMO_RACE_LOOP_H

#include "race_ui/arcade_race_loop.h"

class GranTurismoRaceLoop : public RaceMenuLoop {
public:
    GranTurismoRaceLoop(int mode);
    void save_config();
    void restore_config(int type, int race_type);
    void hide_pre_quick();
    void show_pre_quick();
    void show_result_menu(int has_record);
    virtual ~GranTurismoRaceLoop();
    virtual int step_intro();
    virtual int step_post_race();
    virtual int step_setup_normal();
    virtual int step_finish_normal();
    virtual int step_finish_replay();

    RaceViewLoop m_race_view;
    PreQuickMenuIO m_pre_quick;
    QuickMenu m_quick_menu;
    signed char m_started;
    signed char m_flag_5d1;
    short m_saved_0f;
    short m_saved_car_count;
    short m_saved_countdown;
    short m_saved_type;
    unsigned char pad_5da[6];
};

#endif
