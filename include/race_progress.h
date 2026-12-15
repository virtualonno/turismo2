#ifndef RACE_PROGRESS_H
#define RACE_PROGRESS_H

struct CarStep;
struct RacePosition;
struct RaceProgress;

extern short race_surface_wave_amplitude[8];
extern short race_surface_wave_frequency[8];
extern unsigned char race_surface_wave_scale_flags[8];

struct FeedbackTable {
    unsigned char aero_area_tenths, aero_force_numerator;
    unsigned char limit, percent, alt_limit, alt_percent;
    unsigned char pad06[5];
    unsigned char f0b;
    unsigned char f0c[8], feedback_response_thousandths[8];
    unsigned char f1c[8], surface_resistance_tenths[8], f2c[8], surface_wave_scale_flags[8];
    unsigned char tires[5][16];
    unsigned char f8c;
    unsigned char f8d;
    unsigned char f8e;
    unsigned char f8f;
    unsigned char f90;
    unsigned char f91;
    unsigned char f92;
    unsigned char f93;
    unsigned char f94;
    char pad95[3];
    unsigned char f98[2];
    unsigned char f9a[2];
    unsigned char f9c[2];
    unsigned char f9e[2];
    unsigned char fa0[2];
    unsigned char fa2[2];
    unsigned char fa4[2];
    unsigned char fa6[2];
    unsigned char fa8[2];
    unsigned char faa;
    unsigned char fab;
    unsigned char padac[8];
};
extern struct FeedbackTable g_race_feedback_table;

void get_car_progress_difference(struct CarStep *car0, struct CarStep *car1, int *lap_diff, int *progress_diff);
void race_update_car_positions(struct RacePosition *cars, int count);
void race_init_car_positions(struct RacePosition *cars, int count);
void race_update_car_feedback(struct RaceProgress *car);
void race_value_to_rgb(char v, int *r, int *g, int *b);
void race_compute_wheel_vertical_offsets(short *p);
void race_compute_wheel_offsets(short *p);
void race_prepare_wheel_surface_queries(struct RacePosition *cars, int count);
void race_query_wheel_surfaces(void *state, int count);
void race_apply_wheel_surface_results(struct RacePosition *cars, int count);

#endif
