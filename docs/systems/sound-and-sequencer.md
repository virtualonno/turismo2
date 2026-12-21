# 24-voice SPU sound engine and `SEQG` sequencer

Gran Turismo 2 bypasses Sony's `LIBSPU` and `LIBSND`, driving PlayStation SPU hardware (`0x1F801C00..0x1F801DFF`) and DMA Channel 4 (`0x1F8010C0..0x1F8010C8`) directly from an in-house 24-voice driver in `RESIDENT`. Unlike Gran Turismo 1's SGI IDO-compiled sound module, GT2 compiles its C audio engine under GCC 2.8.1 (`src/RESIDENT/sound_driver.c`, `seq_control.c`, `seq_fade.c`, `voice_pan.c`, `sound_tables.c`, `spu_init_hardware.c`, `spu_dma_transfer.c`) while keeping the interrupt-sensitive voice-pool primitives in hand-written MIPS assembly (`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`, `dma_wait.s`).

## Hardware setup, DMA4, and SPU RAM allocation

`spu_init_hardware` (`spu_init_hardware_body()` in `src/RESIDENT/spu_init_hardware.c`) enables DMA4 (`DPCR |= 0x000B0000`), registers `DMACallback(4, spu_dma_complete)`, clears all 24 voice and mixer volumes, sets `transfer_ctrl = 4`, and writes `SPUCNT = 0xC001` (`ENABLE | UNMUTE | CD_MIX`). `sound_init()` (`src/RESIDENT/sound_driver.c`) sets master volume `0x3FFF`, zeroes `g_sound_voice_state` (968 bytes: 24 `Voice` slots of 40 bytes each plus header), initializes `last_voice = 23`, and configures 60 Hz (NTSC) or 50 Hz (PAL) via `sound_set_rate()`.

SPU DMA4 transfers (`src/RESIDENT/spu_dma_transfer.c`, `src/RESIDENT/dma_wait.s`) program bus delay `0x1F801014`, write `TSA = spu_address >> 3`, round transfers to 64-byte blocks, and wait via `dma_wait_spu`. On `japan/arcade` (`!GT2_SPU_DMA_FLUSH_BLOCK`), `BCR = (size << 16) | 16`; all five later discs (`GT2_SPU_DMA_FLUSH_BLOCK`) add one extra 64-byte flush block (`((size + 1) << 16) | 16`).

The linear SPU RAM allocator (`sound_buffer_state`) starts at `0x1010` (4,112 bytes, above the SPU's reserved `0x0000..0x100F` region) and advances in 16-byte increments as `load_sequence_buffer_file()` streams `INST` and `ENGN` ADPCM samples from CD-ROM. `spu_set_reverb_mode` selects from 10 hardware reverb presets, reserving up to 98,368 bytes at the top of 512 KiB SPU RAM (`spu_reverb_work_bases[10]`) and writing all 32 FIR/comb/allpass reverb registers (`0x1F801DC0..0x1F801DFF`), computing tap delays dynamically for echo/delay modes 7 and 8.

## Lock-byte 24-voice pool protocol (`sound_voice_*.s`)

Main-thread gameplay and the VSync interrupt handler (`update_sound_and_sequences_vsync`, priority `0x20000`) concurrently mutate all 24 `Voice` slots without disabling interrupts, synchronized by a 3-state lock byte (`Voice.lock` at `+4`):

| `Voice.lock` | Meaning | Effect |
| ---: | --- | --- |
| 0 | Unlocked | Eligible for allocation, priority stealing, and VSync flushing. |
| 1 | Handle-locked | Prevents concurrent `voice_alloc` / stealing while verifying `v->handle`; VSync `sound_flush_voices()` still flushes this voice. |
| 2 | Write-barrier | `sound_flush_voices()` skips the voice completely so VSync cannot read torn multi-word pitch/volume/ADSR updates. |

`voice_alloc(prio)` (`src/RESIDENT/sound_voice_alloc.s`) first scans round-robin from `(last_voice + 1) % 24` for `lock == 0 && active == 0`, claims `lock = 1`, and rechecks `active == 0`. If all 24 slots are busy, its second pass steals an active voice with `v->prio >= req_prio` (lower number = higher priority), ranking victims by lowest importance (`prio`), already releasing (`keyon == 0 && trig == 0`), and oldest `age`, and invalidating `*v->handle = -1`. `voice_start` and `voice_set_*` (`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`) upgrade to `lock = 2` across multi-field writes, then release `lock` and set dirty/trigger flags in a single 32-bit word store (`sw $00010700, 4(a0)` in `voice_start`) or restore the saved lock in the `jr $ra` branch delay slot (`sb v1, 4(v0)`).

On VSync, `sound_flush_voices()` (`src/RESIDENT/sound_driver.c`) retires voices whose hardware `envx == 0` or `elapsed > timer` and writes SPU hardware registers in strict order: `KOFF`, then dirty voice parameters (`pitch`/`vol`/`adsr`/`ssa`), then `KON`, then `EON` (reverb mask).

## `SEQG` 16-track sequencer and dual-voice `ENGN` engine synth

`g_seq_state` (724 B; `src/RESIDENT/sound_driver.c`, `seq_control.c`, `seq_fade.c`, `voice_pan.c`, `sound_tables.c`) tracks active 16-track `GtosSequence` streams and 25 polyphonic `GtosSeqSlot` entries feeding the 24 hardware voices. `seq_open()` computes `step = 480,000,000 / rate` (8,000,000 NTSC / 9,600,000 PAL); each VSync steps MIDI-style 7-bit VLQ delta times across note-on (`0x80..0xFF`, quadratic velocity, 128-entry equal-power `voice_pan_table`, 384-entry `voice_pitch_table` at 32 steps/semitone), 14-bit pitch bend (`0x40..0x7F`), 4-level short/long loops (`0x20..0x3F`, opcodes 1 and 2), program (3), volume (4), pan (5), and 24-bit tempo (6). In `seq_fade_tick()` (`src/RESIDENT/seq_fade.c`), the retail fade bug tests `if (f->err_dec < 0)` instead of `if (f->err < 0)`, disabling the Bresenham fractional correction branch ([findings.md](../findings.md)).

For race vehicles, `engine_sound_update()` (`src/RESIDENT/sound_driver.c`) reads `"ENGN"` sample banks (two RPM-banded groups for on-throttle and off-throttle loops), clamps RPM to `>= 200`, crossfades two adjacent RPM bands with a quarter-wave sine curve (`gt_sin_tbl`), clamps pitch slew to 2×/0.5× and volume slew to ±4096 per tick, and enables reverb (`rev = 1`, `adsr = 0x3000F`).

## Direct SPU DMA4, lock-byte voice pool, `SEQG`, and `ENGN` pipeline

```mermaid
flowchart LR
    subgraph LOAD["Sample Upload & SPU RAM (512 KiB)"]
        CD_ADPCM["load_sequence_buffer_file: INST / ENGN ADPCM from CD-ROM"]
        DMA4["spu_dma_transfer (DMA4 0x1F8010C0, 64 B blocks + flush block on late discs) → dma_wait_spu / spu_dma_complete"]
        SPURAM["SPU RAM: 0x1010.. linear bump allocator (16 B step); top up to 98,368 B reserved for 10 reverb presets (spu_set_reverb_mode)"]
        CD_ADPCM --> DMA4 --> SPURAM
    end

    subgraph PRODUCERS["Main-thread & VSync Producers"]
        SEQG["SEQG 16-track sequencer (g_seq_state, 25 GtosSeqSlot): 7-bit VLQ delta, 128-entry pan, 384-entry pitch, seq_fade_tick"]
        ENGN["ENGN dual-voice engine synth (engine_sound_update): on/off-throttle RPM crossfade (gt_sin_tbl), pitch/vol slew clamps"]
        SFX["Gameplay / UI SFX callers"]
    end

    subgraph POOL["24-Voice Lock-Byte Pool (g_sound_voice_state, 968 B; sound_voice_*.s)"]
        ALLOC["voice_alloc (round-robin + priority steal) → lock = 1 (handle-locked)"]
        MUT["voice_start / voice_set_* → lock = 2 (write barrier across multi-field update) → single 32-bit store restores lock = 0 + dirty bits"]
        ALLOC --> MUT
    end

    subgraph VSYNC["VSync Handler (update_sound_and_sequences_vsync, prio 0x20000)"]
        FLUSH["sound_flush_voices: skip lock == 2; retire envx == 0 or elapsed past timer; write SPU MMIO (0x1F801C00) strictly: KOFF → dirty pitch/vol/adsr/ssa → KON → EON"]
    end

    SEQG --> ALLOC
    ENGN --> ALLOC
    SFX --> ALLOC
    MUT --> FLUSH
    SPURAM -.->|"ADPCM SSA pointers"| FLUSH
```
