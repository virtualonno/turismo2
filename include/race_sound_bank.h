#ifndef INCLUDE_RACE_SOUND_BANK_H
#define INCLUDE_RACE_SOUND_BANK_H

typedef struct RaceSoundBankStartState { unsigned char pad_00[0xd4394]; unsigned char sound_bank[12]; unsigned char sound_bank_buffer[1280]; unsigned char pad_d48a0[0x11d702 - 0xd48a0]; unsigned char sound_bank_started; } RaceSoundBankStartState;

#endif /* INCLUDE_RACE_SOUND_BANK_H */
