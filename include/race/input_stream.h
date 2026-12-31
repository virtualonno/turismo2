#ifndef INPUT_STREAM_H
#define INPUT_STREAM_H

#define INPUT_RUN_REPEAT_MASK    0x07
#define INPUT_RUN_HAS_PAD_FLAGS  0x08
#define INPUT_RUN_HAS_BUTTONS    0x10
#define INPUT_RUN_HAS_STEER      0x20
#define INPUT_RUN_HAS_PEDALS     0x40
#define INPUT_RUN_EXT_REPEAT     0x80

typedef struct InputSample {
    unsigned char pad_flags;
    unsigned char buttons;
    unsigned char steer;
    unsigned char throttle;
    unsigned char brake;
} InputSample;

struct InputStream {
    int length;
    int remaining;
    int repeat;
    unsigned short ended;
    unsigned short offset;
    unsigned short size;
    unsigned short capacity;
    unsigned char flags;
    unsigned char pad_flags;
    unsigned char buttons;
    unsigned char steer;
    unsigned char pedals;
    unsigned char data[1];
};

void reset_car_buffer(struct InputStream *buf, int keep, unsigned short capacity);
void input_stream_play(struct InputStream *stream, InputSample *sample);
void input_stream_put_run(struct InputStream *stream);
void input_stream_record(struct InputStream *stream, InputSample *sample);
void input_stream_finish(struct InputStream *stream, int discard);

#endif
