#ifndef SCREEN_VIEW_LOOP_H
#define SCREEN_VIEW_LOOP_H

class ScreenViewLoop {
public:
    ScreenViewLoop();
    virtual ~ScreenViewLoop();
    virtual void run();
    virtual void on_start();
    virtual int should_continue();
    virtual void on_step();
    virtual void on_end();
    int exec();
};

#endif
