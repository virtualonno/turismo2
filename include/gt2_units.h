#ifndef GT2_UNITS_H
#define GT2_UNITS_H

#include "gt2_config.h"

/*
 * Regional unit conversions and currency formatting helpers.
 *
 * Internal car specs store horsepower in metric PS and mass in kg.
 * Western builds convert PS -> HP via `* 1000 / 1014`; USA builds convert
 * kg -> lbs via `* 22046 / 10000`.
 */

#if GT2_POWER_UNIT_PS
#define GT2_PS_TO_DISPLAY_POWER(ps) (ps)
#else
#define GT2_PS_TO_DISPLAY_POWER(ps) ((ps) * 1000 / 1014)
#endif

#if GT2_WEIGHT_UNIT_LBS
#define GT2_KG_TO_DISPLAY_WEIGHT(kg) ((kg) * 22046 / 10000)
#else
#define GT2_KG_TO_DISPLAY_WEIGHT(kg) (kg)
#endif

#if GT2_TORQUE_UNIT_LBFT
#define GT2_KGFM_TO_DISPLAY_TORQUE(kgfm) ((kgfm) * 72329 / 10000)
#else
#define GT2_KGFM_TO_DISPLAY_TORQUE(kgfm) (kgfm)
#endif

/* Japanese credits append "00" (100-yen units); Western builds format 1:1. */
#if GT2_CREDITS_SCALE_YEN
#define GT2_FINISH_CREDIT_DIGITS(buf, len) \
    ((buf)[(len)] = '0', (buf)[(len) + 1] = '0', (buf)[(len) + 2] = 0, (len) += 2)
#else
#define GT2_FINISH_CREDIT_DIGITS(buf, len) ((buf)[(len)] = 0)
#endif

#if GT2_LOCALE_US
#define GT2_FORWARD_SPEED_SCALE 0xdfbdd
#define GT2_SPEED_HUNDREDTHS(speed) ((speed) * 1000000 / 16093)
#define GT2_LICENSE_SPEED(speed) ((speed) * 10000 / 16093)
#define GT2_SPEED_IMAGE_OFFSET 6
#else
#define GT2_FORWARD_SPEED_SCALE 0x168000
#define GT2_SPEED_HUNDREDTHS(speed) ((speed) * 100)
#define GT2_LICENSE_SPEED(speed) (speed)
#define GT2_SPEED_IMAGE_OFFSET 0
#endif

#endif /* GT2_UNITS_H */
