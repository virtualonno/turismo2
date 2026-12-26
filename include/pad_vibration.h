#ifndef PAD_VIBRATION_H
#define PAD_VIBRATION_H

#ifdef __cplusplus
extern "C" {
#endif

struct PadVibSource;
struct PadAxisSource;
struct PadAxes;
struct PadPorts;
extern struct PadPorts g_pad_ports_state;
int PadGetState(int port);
int PadSetAct(int port, unsigned char *data, int len);
int PadSetActAlign(int port, unsigned char *data);
void pad_update_analog_levels(struct PadAxes *, unsigned, const unsigned short *);
void pad_update_vibration_levels(struct PadVibSource *src);
void pad_update_digital_buttons(struct PadAxisSource *src, int buttons);
void pad_update_buttons_and_axes(struct PadAxes *, unsigned, const unsigned short *);
int pad_map_button_bits(int port, unsigned char *data, int len);
void pad_buttons_update(void *dst, int src);
void pad_update_directional_force(struct PadVibSource *src);
void pad_update_buttons_and_single_axis(struct PadAxisSource *src, int port, unsigned short *raw, int keep);
void pad_set_port_value(int port, int value);

#ifdef __cplusplus
}
#endif

#endif
