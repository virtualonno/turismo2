#ifndef RACE_HUD_DISPLAY_H
#define RACE_HUD_DISPLAY_H

struct ViewCam;

void race_hud_start_finish_display(short *value);
void race_hud_draw_single_view(void *view, void *car, void *arg3);
void race_hud_draw_replay_car_name(void *view, int index);
void race_hud_draw_split_view(void *view, void *car, struct ViewCam *cam);
void race_load_sprite_texture_pair(unsigned char *draw, unsigned int *pack);

typedef struct RaceHudBoostInput { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostInput;

typedef struct RaceHudMessageInput { unsigned char pad[1936]; unsigned char message_code; } RaceHudMessageInput;

typedef struct RaceHudBannerImage { unsigned char u, v; unsigned short clut, w, h, tpage; } RaceHudBannerImage;

typedef struct RaceHudTexturedQuad { unsigned color; short x0, y0; unsigned char u0, v0; unsigned short clut; short x1, y1; unsigned char u1, v1; unsigned short tpage; short x2, y2; unsigned char u2, v2; unsigned short pad1; short x3, y3; unsigned char u3, v3; unsigned short pad2; } RaceHudTexturedQuad;

typedef struct RaceHudStandingEntry { char pad[144]; char name[64]; } RaceHudStandingEntry;

typedef struct RaceHudGaugeImage { unsigned int uv, size; unsigned short page; } RaceHudGaugeImage;

typedef struct RaceHudView { unsigned char pad[140]; unsigned long *draw; } RaceHudView;

typedef struct RaceHudCarState { unsigned char pad_00[24]; short lap_log_selector; unsigned char pad_1a[1562]; short lap; unsigned char pad_636[6]; short pedal_levels[3]; unsigned char pad_642[2]; unsigned char gear; unsigned char gear_state; unsigned char pad_646[146]; short engine_speed; unsigned short speed_hundredths; unsigned char pad_6dc[76]; unsigned char finished; unsigned char pad_729[83]; signed char position; unsigned char pad_77d[47]; int lap_start_time; unsigned char pad_7b0[208]; short dial_image; unsigned char pad_882[4]; short engine_speed_limit; short dial_segment_count; short redline_segment; struct { int inner, outer; } dial_points[64]; signed char warning, message_type; short time_timer, difference_timer, message_timer; unsigned int notification_time; char *notification_label; unsigned int previous_time, current_time; unsigned char pad_aac[148]; } RaceHudCarState;

typedef struct RaceHudSetupEntry { unsigned char pad[144]; char name[64]; } RaceHudSetupEntry;

typedef struct RaceHudLapLog { unsigned char pad_00[4]; short count; unsigned char pad_06[2]; struct { int time; unsigned char pad_04[16]; } entries[12]; int total; } RaceHudLapLog;

typedef struct RaceHudSpriteImage { unsigned int uv; union { unsigned int size; struct { unsigned short w, h; } dim; } extent; unsigned short page; } RaceHudSpriteImage;

typedef struct RaceHudPedalCar { char pad[0x63c]; short values[3]; } RaceHudPedalCar;

typedef struct RaceHudBannerQuad { unsigned color; short x0, y0; unsigned char u0, v0; unsigned short clut; short x1, y1; unsigned char u1, v1; unsigned short tpage; short x2, y2; unsigned char u2, v2; unsigned short pad1; short x3, y3; unsigned char u3, v3; unsigned short pad2; } RaceHudBannerQuad;

typedef struct RaceHudBoostReadout { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostReadout;

typedef struct RaceHudCamera { unsigned char pad[263]; unsigned char hud_mode; } RaceHudCamera;

typedef struct RaceHudPointsEntry { char pad[144]; char name[64]; } RaceHudPointsEntry;

typedef struct RaceHudDial { short image, pad[3], count, red; struct { int inner, outer; } point[1]; } RaceHudDial;

typedef struct RaceHudPedalState { char pad[0x63c]; short values[3]; } RaceHudPedalState;

typedef struct RaceHudTimeDisplay { char pad[524]; signed char warning, type; short timer, diffTimer, messageTimer; unsigned int time; char *label; unsigned int previous, current; } RaceHudTimeDisplay;

typedef struct RaceHudPedalInput { char pad[0x63c]; short values[3]; } RaceHudPedalInput;

typedef struct RaceHudSimCarView { unsigned char bytes[2880]; } RaceHudSimCarView;

typedef struct RaceHudSimulationView { unsigned char pad[388]; RaceHudSimCarView cars[6]; } RaceHudSimulationView;

typedef struct RaceHudContextView { int hdr; RaceHudSimulationView sim; } RaceHudContextView;

typedef struct RaceHudBoostReadings { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostReadings;

typedef struct RaceHudFinishEntry { char pad[144]; char name[64]; } RaceHudFinishEntry;

typedef struct RaceHudFinishRowRect { unsigned int color; short x, y, w, h; } RaceHudFinishRowRect;

typedef struct RaceHudStandingsEntry { char pad[144]; char name[64]; } RaceHudStandingsEntry;

typedef struct RaceHudReplayView { char pad[140]; unsigned long *draw; } RaceHudReplayView;

typedef struct RaceHudReplayCarEntry { char pad[144]; char text[64]; } RaceHudReplayCarEntry;

typedef struct RaceHudResultCar { char bytes[2880]; } RaceHudResultCar;

typedef struct RaceHudResultSimulation { char pad[388]; RaceHudResultCar cars[6]; } RaceHudResultSimulation;

typedef struct RaceHudResultContext { int hdr; RaceHudResultSimulation sim; } RaceHudResultContext;

typedef struct RaceHudTachometerCar { unsigned char pad[1604], gear, state, gap[146]; short speed; unsigned short value; unsigned char rest[426]; short limit; } RaceHudTachometerCar;

typedef struct RaceHudBoostCar { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostCar;

typedef struct RaceHudStandingsCarSlot { unsigned char bytes[2880]; } RaceHudStandingsCarSlot;

typedef struct RaceHudStandingsSimulation { unsigned char pad[388]; struct RaceHudStandingsCarSlot cars[6]; } RaceHudStandingsSimulation;

typedef struct RaceHudBanner { unsigned char u, v; unsigned short clut, w, h, tpage; } RaceHudBanner;

typedef struct RaceHudStandingsRect { unsigned int color; short x, y, w, h; } RaceHudStandingsRect;

typedef struct RaceHudPedalInputView { char pad[0x63c]; short values[3]; } RaceHudPedalInputView;

typedef struct RaceHudTachometerReadout { unsigned char pad[1604], gear, state, gap[146]; short speed; unsigned short value; unsigned char rest[426]; short limit; } RaceHudTachometerReadout;

typedef struct RaceHudBoostGaugeState { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostGaugeState;

typedef struct RaceHudResultsCar { unsigned char pad[1588]; short lap; unsigned char pad_0x636[242]; unsigned char finished; unsigned char pad_0x729[83]; signed char position; unsigned char pad_0x77d[47]; int elapsed_time; unsigned char pad_0x7b0[912]; } RaceHudResultsCar;

typedef struct RaceHudResultsSimulation { unsigned char pad[388]; struct RaceHudResultsCar cars[6]; } RaceHudResultsSimulation;

typedef struct RaceHudRowRect { unsigned int color; short x, y, w, h; } RaceHudRowRect;

typedef struct RaceHudTimingImage { unsigned int uv, size; unsigned short page, pad; } RaceHudTimingImage;

typedef struct RaceHudTimeNotification { char pad[524]; signed char warning, type; short timer, diffTimer, messageTimer; unsigned int time; char *label; unsigned int previous, current; } RaceHudTimeNotification;

typedef struct RaceHudReplayEntry { char pad[144]; char text[64]; } RaceHudReplayEntry;

typedef struct RaceHudBoostGaugeView { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostGaugeView;

typedef struct RaceHudTachometer { short mode, red, limit, max, ticks, warning; short marks[0][4]; } RaceHudTachometer;

typedef struct RaceHudStandingRect { unsigned int color; short x, y, w, h; } RaceHudStandingRect;

typedef struct RaceHudGauge { unsigned char pad[1604], gear, state, gap[146]; short speed; unsigned short value; unsigned char rest[426]; short limit; } RaceHudGauge;

typedef struct RaceHudNotificationDisplay { char pad[524]; signed char warning, type; short timer, diffTimer, messageTimer; unsigned int time; char *label; unsigned int previous, current; } RaceHudNotificationDisplay;

typedef struct RaceHudWheelValues { int v[4]; } RaceHudWheelValues;

typedef struct RaceHudSetupCarEntry { char pad[144]; union { char name[64]; char text[64]; }; } RaceHudSetupCarEntry;

typedef struct RaceHudBoostPressureView { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostPressureView;

typedef struct RaceHudResultsCarSlot { unsigned char pad[2880]; } RaceHudResultsCarSlot;

typedef struct RaceHudLapTimeLog { int pad; short count; short pad2; struct { int time; int rest[4]; } entries[12]; int total; } RaceHudLapTimeLog;

typedef struct RaceHudSpriteDescriptor { unsigned int uv; union { unsigned int size; struct { unsigned short w, h; }; }; unsigned short page; } RaceHudSpriteDescriptor;

typedef struct RaceHudTachometerState { unsigned char pad[1604], gear, state, gap[146]; short speed; unsigned short value; unsigned char rest[426]; short limit; } RaceHudTachometerState;

typedef struct RaceHudTachometerCarView { unsigned char pad[1604], gear, state, gap[146]; short speed; unsigned short value; unsigned char rest[426]; short limit; } RaceHudTachometerCarView;

typedef struct RaceHudBannerTexturedQuad { unsigned color; short x0, y0; unsigned char u0, v0; unsigned short clut; short x1, y1; unsigned char u1, v1; unsigned short tpage; short x2, y2; unsigned char u2, v2; unsigned short pad1; short x3, y3; unsigned char u3, v3; unsigned short pad2; } RaceHudBannerTexturedQuad;

typedef struct RaceHudBoostCarView { char pad[340]; short limit; char rest[1560]; short value; } RaceHudBoostCarView;

#endif
