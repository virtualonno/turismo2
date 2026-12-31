#ifndef RACE_DEVELOPMENT_H
#define RACE_DEVELOPMENT_H

#include "race_ui/race_menu_loop.h"

class RaceDevelopment : public RaceViewLoop {
public:
    RaceDevelopment();
    virtual ~RaceDevelopment();
};

extern "C" {
void race_run_development(int mode);
void race_overlay_exit_default(void);
void overlay_return(int mode);
}

#endif
