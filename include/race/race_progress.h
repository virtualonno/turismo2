#ifndef RACE_PROGRESS_H
#define RACE_PROGRESS_H

struct RaceCarMotion;
struct RaceSimulationCarEntry;

extern short race_surface_wave_amplitude[8];
extern short race_surface_wave_frequency[8];
extern unsigned char race_surface_wave_scale_flags[8];

struct FeedbackTable {
    unsigned char aero_area_tenths, aero_force_numerator;
    unsigned char limit, percent, alt_limit, alt_percent;
    unsigned char aero_flags[5];
    unsigned char feedback_curve_point_count;
    unsigned char feedback_speed_breakpoints_raw[8], feedback_response_thousandths[8];
    unsigned char surface_wave_amplitude_mm[8], surface_resistance_tenths[8], surface_wave_frequency_tenths[8], surface_wave_scale_flags[8];
    unsigned char tires[5][16];
    unsigned char skid_velocity_scale;
    unsigned char skid_velocity_cap;
    unsigned char skid_drive_slip_slope;
    unsigned char skid_brake_slip_slope;
    unsigned char skid_slip_cap;
    unsigned char skid_slip_bias;
    unsigned char skid_total_cap;
    unsigned char skid_total_threshold;
    unsigned char skid_offroad_speed_slope;
    unsigned char skid_flags[3];
    unsigned char dust_slip_angle_scale[2];
    unsigned char dust_slip_angle_cap[2];
    unsigned char dust_drive_slip_slope[2];
    unsigned char dust_brake_slip_slope[2];
    unsigned char dust_slip_cap[2];
    unsigned char dust_slip_bias[2];
    unsigned char dust_total_cap[2];
    unsigned char dust_total_threshold[2];
    unsigned char dust_emission_interval[2];
    unsigned char dust_offroad_speed_slope;
    unsigned char dust_offroad_speed_cap;
    unsigned char dust_flags[8];
};
extern struct FeedbackTable g_race_feedback_table;

void get_car_progress_difference(struct RaceCarMotion *car0, struct RaceCarMotion *car1, int *lap_diff, int *progress_diff);
void race_update_car_positions(struct RaceSimulationCarEntry *cars, int count);
void race_init_car_positions(struct RaceSimulationCarEntry *cars, int count);
void race_update_car_feedback(struct RaceCarMotion *car);
void race_value_to_rgb(char v, int *r, int *g, int *b);
void race_compute_wheel_vertical_offsets(struct RaceCarMotion *car);
void race_compute_wheel_offsets(struct RaceCarMotion *car);
void race_prepare_wheel_surface_queries(struct RaceSimulationCarEntry *cars, int count);
void race_query_wheel_surfaces(struct RaceSimulationCarEntry *cars, int count);
void race_apply_wheel_surface_results(struct RaceSimulationCarEntry *cars, int count);

#endif
