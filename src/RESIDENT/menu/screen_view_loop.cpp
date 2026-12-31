#include "menu/screen_view_loop.h"

ScreenViewLoop::ScreenViewLoop()
{
}

ScreenViewLoop::~ScreenViewLoop()
{
}

int ScreenViewLoop::exec()
{
    run();
    return 0;
}

void ScreenViewLoop::run()
{
    on_start();
    while (should_continue()) {
        on_step();
    }
    on_end();
}

void ScreenViewLoop::on_start()
{
}

int ScreenViewLoop::should_continue()
{
    return 1;
}

void ScreenViewLoop::on_step()
{
}

void ScreenViewLoop::on_end()
{
}
