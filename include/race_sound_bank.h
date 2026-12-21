#ifndef INCLUDE_RACE_SOUND_BANK_H
#define INCLUDE_RACE_SOUND_BANK_H

struct RaceSoundBankSlot {
    unsigned char data[12];
};

typedef struct RaceSoundBankStartState {
    unsigned char _unk_0x00[0xd4394];
    unsigned char sound_bank[12];
    unsigned char sound_bank_buffer[1280];
    struct RaceSoundBankSlot slots[4];
    unsigned char workspace[1024];
    unsigned char _unk_0xd4cd0[0x11d702 - 0xd4cd0];
    unsigned char sound_bank_started;
} RaceSoundBankStartState;

#endif /* INCLUDE_RACE_SOUND_BANK_H */
