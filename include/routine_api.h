#ifndef ROUTINE_API_H
#define ROUTINE_API_H

#include "render/view_clip.h"
#include "car/packed_lookup_api.h"
#include "render/color_rect.h"
#include "render/rounded_end_box.h"
#include "car/front_wheel_height.h"
#include "car/car_prep_entry.h"
#include "menu/level_meter.h"
#include "race_ui/session_name.h"
#include "race_ui/race_key_text.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CourseRecord;
struct CameraView;
struct SessionCourse;
struct VolumeKey;
struct KeyEntry;

void ot_layer_set_clip(ViewOtLayer *layer, ViewRect *rect);

int drawNumericTextRightAligned(KeyText *font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int sign_adjust, int decimalPointXOffset);
struct CourseRecord *get_current_course_record(void);
int compute_scaled_front_wheel_height_delta(struct FrontWheelHeightRecord *data);
int render_vehicle_model_lod(unsigned char *view, unsigned char *vehicle, int flag);
unsigned int *volume_find_pair_by_key(unsigned int key);
void volume_read_file(unsigned int file_id, void *dest);
unsigned int resolve_packed_event_row(unsigned int packedEventReference);
unsigned int encode_five_character_code(const char *code);
void overlay_switch_to_entry(int mode, int entry, ...);
int drawTransitionScreenDetail(struct KeyEntry *detail, unsigned long *draw);
void build_packed_car_record_with_overrides(unsigned char *source, CarRecord *dest);
int find_course_index(int course_id);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code);

#ifdef __cplusplus
}
#endif

#endif
