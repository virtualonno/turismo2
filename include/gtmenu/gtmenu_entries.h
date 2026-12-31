#ifndef GTMENU_ENTRIES_H
#define GTMENU_ENTRIES_H

struct CarSettings { int words[33]; };
struct CarMenuEntry {
    int id, value;
    struct CarSettings settings;
    int category, price;
    unsigned short weight, torque, power;
    unsigned char colors[7];
    short status;
};
struct MenuList { short count; struct CarMenuEntry entries[100]; int extra; short selected; };
struct EntrySpec {
    unsigned char spec_id[8];
    short front_extent_mm;
    short rear_extent_mm;
    short width_mm;
    short height_mm;
    short wheelbase_mm;
    unsigned char front_weight_percent;
    unsigned char min_rpm;
    short front_track_mm;
    short rear_track_mm;
    short gear_ratios[8];
    short final_drive;
    unsigned char gear_count;
    unsigned char flywheel_mass_percent;
    unsigned char engine_brake_torque;
    unsigned char boost_limit;
    unsigned char front_setting_tenths;
    unsigned char rear_setting_tenths;
    unsigned char engine_spec_flags;
    unsigned char shift_rpm_hi;
    unsigned char max_rpm;
    unsigned char rpm_scale;
    unsigned char curve_rpm[16];
    unsigned char steering_point_count;
    unsigned char steering_speeds[6];
    unsigned char steering_angles[6];
    unsigned char steering_curve_tail[5];
    unsigned char curve_points;
    unsigned char yaw_inertia;
    unsigned char pitch_inertia;
    unsigned char roll_inertia;
    short weight;
    unsigned char body_type;
    unsigned char idle_rpm_tens;
    unsigned char steering_angle_degrees;
    unsigned char steering_rate_degrees;
    unsigned char front_scale;
    unsigned char rear_scale;
    unsigned char drag_percent;
    unsigned char rear_scale_base;
    unsigned char wheel_inertia[2];
    unsigned char tire_aspect_code[2];
    unsigned char front_tire_width_code;
    unsigned char rear_tire_width_code;
    unsigned char tire_rim_code[2];
    unsigned char front_camber;
    unsigned char rear_camber;
    unsigned char front_suspension[12];
    unsigned char rear_suspension[12];
    unsigned char front_grip;
    unsigned char rear_grip;
    unsigned char front_downforce;
    unsigned char rear_downforce;
    unsigned char category;
};

void gtmenu_init_car_entry(struct CarMenuEntry *entry, int id, int category, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);
void gtmenu_remove_car_entry(struct MenuList *list, int i);
int gtmenu_add_car_entry(struct MenuList *list, int id, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);
struct MenuList;
void gtmenu_move_car_entry(struct MenuList *base, int from, int to);
#endif
