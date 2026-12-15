# 24-Voice SPU Sound Engine and `SEQG` Sequencer

Gran Turismo 2 completely bypasses Sony's `LIBSPU` and `LIBSND`, driving PlayStation SPU hardware (`0x1F801C00..0x1F801DFF`) and DMA Channel 4 (`0x1F8010C0..0x1F8010C8`) directly from an in-house 24-voice driver in `RESIDENT`. Unlike Gran Turismo 1's SGI IDO-compiled sound module, GT2 compiles its C audio engine natively under GCC 2.8.1 (`src/RESIDENT/sound_driver.c`, `seq_control.c`, `seq_fade.c`, `voice_pan.c`, `sound_tables.c`, `spu_init_hardware.c`, `spu_dma_transfer.c`) while retaining the interrupt-sensitive voice-pool primitives in hand-written MIPS assembly (`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`, `dma_wait.s`).

## Hardware Setup, DMA4, and SPU RAM Allocation

- **Initialization (`src/RESIDENT/spu_init_hardware.c`, `src/RESIDENT/sound_driver.c`):** `spu_init_hardware` (`spu_init_hardware_body()`) enables DMA4 (`DPCR |= 0x000B0000`), registers `DMACallback(4, spu_dma_complete)`, clears all 24 voice and mixer volumes, sets `transfer_ctrl = 4`, and writes `SPUCNT = 0xC001` (`ENABLE | UNMUTE | CD_MIX`). `sound_init()` sets master volume `0x3FFF`, zeroes `g_sound_voice_state` (`968` bytes = `24 × 40`-byte `Voice` slots + header), initializes `last_voice = 23`, and configures `60` Hz (NTSC) or `50` Hz (PAL) via `sound_set_rate()`.
- **SPU DMA4 transfers (`src/RESIDENT/spu_dma_transfer.c`, `src/RESIDENT/dma_wait.s`):** Programs bus delay `0x1F801014`, writes `TSA = spu_address >> 3`, rounds transfers to 64-byte blocks, and waits via `dma_wait_spu`. On `japan/arcade` (`!GT2_SPU_DMA_FLUSH_BLOCK`), `BCR = (size << 16) | 16`; all five later discs (`GT2_SPU_DMA_FLUSH_BLOCK`) add one extra 64-byte flush block (`((size + 1) << 16) | 16`).
- **Linear SPU RAM allocator:** `sound_buffer_state` starts at **`0x1010`** (`4,112` bytes, above the SPU's reserved `0x0000..0x100F` region) and advances in 16-byte increments as `load_sequence_buffer_file()` streams `INST` and `ENGN` ADPCM samples from CD-ROM.
- **10 hardware reverb presets (`spu_set_reverb_mode`):** Reserves up to `98,368` bytes at the top of 512 KiB SPU RAM (`spu_reverb_work_bases[10]`) and writes all 32 FIR/comb/allpass reverb registers (`0x1F801DC0..0x1F801DFF`), dynamically computing tap delays for echo/delay modes `7` and `8`.

## Lock-Byte 24-Voice Pool Protocol (`sound_voice_*.s`)

Main-thread gameplay and the VSync interrupt handler (`update_sound_and_sequences_vsync`, priority `0x20000`) concurrently mutate all 24 `Voice` slots **without disabling interrupts**, synchronized by a **3-state lock byte (`Voice.lock` at `+4`)**:

| `Voice.lock` | Meaning | Effect |
| ---: | --- | --- |
| `0` | Unlocked | Eligible for allocation, priority stealing, and VSync flushing. |
| `1` | Handle-locked | Prevents concurrent `voice_alloc` / stealing while verifying `v->handle`; VSync `sound_flush_voices()` still flushes this voice. |
| `2` | Write-barrier | `sound_flush_voices()` skips the voice completely so VSync cannot read torn multi-word pitch/volume/ADSR updates. |

- **`voice_alloc(prio)` (`src/RESIDENT/sound_voice_alloc.s`):** Pass 1 round-robins from `(last_voice + 1) % 24` for `lock == 0 && active == 0`, claims `lock = 1`, and double-checks `active == 0`. Pass 2 steals an active voice with `v->prio >= req_prio` (lower number = higher priority), ranking victims by lowest importance (`prio`), already releasing (`keyon == 0 && trig == 0`), and oldest `age`, invalidating `*v->handle = -1`.
- **`voice_start` & `voice_set_*` (`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`):** Upgrade to `lock = 2` across multi-field writes, then atomically release `lock` and set dirty/trigger flags in a single 32-bit word store (`sw $00010700, 4(a0)` in `voice_start`) or restore the saved lock in the `jr $ra` branch delay slot (`sb v1, 4(v0)`).
- **VSync commit (`sound_flush_voices()` in `src/RESIDENT/sound_driver.c`):** Retires voices whose hardware `envx == 0` or `elapsed > timer` and writes SPU hardware registers in strict hardware-safe order: **`KOFF` -> dirty voice parameters (`pitch`/`vol`/`adsr`/`ssa`) -> `KON` -> `EON` (reverb mask)**.

## `SEQG` 16-Track Sequencer and Dual-Voice `ENGN` Engine Synth

- **`SEQG` sequencer (`src/RESIDENT/sound_driver.c`, `seq_control.c`, `seq_fade.c`, `voice_pan.c`, `sound_tables.c`):**
  - `g_seq_state` (`724` B) tracks active 16-track `GtosSequence` streams and `25` polyphonic `GtosSeqSlot` entries feeding the 24 hardware voices.
  - `seq_open()` computes `step = 480,000,000 / rate` (`8,000,000` NTSC / `9,600,000` PAL); each VSync steps MIDI-style 7-bit VLQ delta times across note-on (`0x80..0xFF`, quadratic velocity, 128-entry equal-power `voice_pan_table`, 384-entry `voice_pitch_table` at 32 steps/semitone), 14-bit pitch bend (`0x40..0x7F`), 4-level short/long loops (`0x20..0x3F`, opcodes `1`/`2`), program (`3`), volume (`4`), pan (`5`), and 24-bit tempo (`6`).
  - **Preserved retail fade bug:** `seq_fade_tick()` (`src/RESIDENT/seq_fade.c`) tests `if (f->err_dec < 0)` instead of `if (f->err < 0)`, disabling the Bresenham fractional correction branch ([findings.md](../findings.md)).
- **Dual-voice RPM crossfade engine synth (`engine_sound_update()` in `src/RESIDENT/sound_driver.c`):** Reads `"ENGN"` sample banks (two RPM-banded groups for on-throttle and off-throttle loops), clamps RPM to `>= 200`, crossfades two adjacent RPM bands with a quarter-wave sine curve (`gt_sin_tbl`), clamps pitch slew to `2×`/`0.5×` and volume slew to `±4096` per tick, and locks reverb on (`rev = 1`, `adsr = 0x3000F`).
