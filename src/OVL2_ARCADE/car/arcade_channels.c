#include "arcade/arcade_channels.h"
#include "arcade/arcade_dispatch.h"

/* Only channel 1 selects chan1. All other channel values use chan0. */
void *arcade_dispatch_channel(void *arg, int channel)
{
    ArcadeDispatchContext *ctx = g_arcade_dispatch_ctx;
    void *target = ctx->chan0;

    if (channel == 1) {
        target = ctx->chan1;
    }
    return stride_table_find_row_by_key(target, arg);
}

unsigned int get_car_variant_values_and_codes(unsigned int car_code, unsigned short **values_out, unsigned char **codes_out);

int arcade_get_table_char(unsigned int table, int index)
{
    unsigned short *values;
    char *chars;

    get_car_variant_values_and_codes(table, &values, &chars);
    return chars[index];
}
