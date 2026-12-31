# 24-voice SPU sound engine and `SEQG` sequencer

Gran Turismo 2 bypasses Sony's `LIBSPU` and `LIBSND`, driving PlayStation SPU hardware
(`0x1F801C00..0x1F801DFF`) and DMA Channel 4 (`0x1F8010C0..0x1F8010C8`) directly from an in-house
24-voice driver in `RESIDENT`. Unlike Gran Turismo 1's SGI IDO-compiled sound module, GT2 compiles
its C audio engine under GCC 2.8.1 (`src/RESIDENT/audio/sound_driver.c`, `seq_control.c`,
`seq_fade.c`, `voice_pan.c`, `sound_tables.c`, `spu_init_hardware.c`, `spu_dma_transfer.c`) while
keeping the interrupt-sensitive voice-pool primitives in hand-written MIPS assembly
(`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`, `dma_wait.s`).

## Hardware setup, DMA4, and SPU RAM allocation

`spu_init_hardware_body()` (`src/RESIDENT/audio/spu_init_hardware.c`, entered via
`PSX_ENTRY_spu_init_hardware`) enables DMA Channel 4 (`DPCR |= 0x000B0000`), registers
`DMACallback(4, spu_dma_complete)`, silences all 24 voices and master/CD mixers, sets
`transfer_ctrl = 4`, and writes `SPUCNT = 0xC001` (`ENABLE | UNMUTE | CD_MIX`). `sound_init()`
(`src/RESIDENT/audio/sound_driver.c`) sets master volume `0x3FFF`, zeroes `g_sound_voice_state`
(968 bytes: 24 `Voice` slots of 40 bytes each plus header), initializes `last_voice = 23`, and sets
the 60 Hz (NTSC) or 50 Hz (PAL) tick base via `sound_set_rate()`.

SPU DMA4 transfers (`src/RESIDENT/audio/spu_dma_transfer.c`, `src/RESIDENT/runtime/dma_wait.s`) configure
bus delay `0x1F801014`, program `TSA = spu_address >> 3`, round transfers to 64-byte blocks, and
spin on `dma_wait_spu`. On `japan/arcade` (`!GT2_SPU_DMA_FLUSH_BLOCK`), `BCR = (size << 16) | 16`;
all five later discs (`GT2_SPU_DMA_FLUSH_BLOCK = 1`) append one extra 64-byte flush block
(`((size + 1) << 16) | 16`) to flush the SPU transfer FIFO cleanly.

### 512 KiB SPU RAM map

| SPU RAM range | Size | Owner | Notes |
| --- | ---: | --- | --- |
| `0x00000..0x0100F` | 4,112 B | Hardware / CD-XA ring | Reserved SPU capture and CD audio buffers |
| `0x01010..reverb_base` | ~409–507 KiB | Linear bump allocator (`sound_buffer_state`) | Advances in 16-byte steps as `load_sequence_buffer_file()` uploads `/sound/sys.ins`, `INST`, and `ENGN` ADPCM banks; races save and restore `sound_buffer_state` across transient car banks |
| `reverb_base..0x7FFFF` | Up to 98,368 B | Hardware reverb work area | Sized by `spu_reverb_work_bases[10]` via `spu_set_reverb_mode()`, programming all 32 FIR/comb/allpass registers (`0x1F801DC0..0x1F801DFF`) and computing tap delays dynamically for echo/delay presets 7 and 8 |

## Lock-byte 24-voice pool protocol

Main-thread gameplay and the VSync interrupt handler (`update_sound_and_sequences_vsync`, priority
`0x20000`) concurrently mutate all 24 `Voice` slots without masking interrupts, synchronized by a
3-state lock byte (`Voice.lock` at `+4`):

| `Voice.lock` | State | Concurrency effect |
| ---: | --- | --- |
| `0` | Unlocked | Eligible for allocation, priority stealing, and VSync register flushing |
| `1` | Handle-locked | Blocks concurrent `voice_alloc()` stealing while verifying `v->handle`; VSync `sound_flush_voices()` still flushes this voice |
| `2` | Write-barrier | `sound_flush_voices()` skips the slot entirely so VSync cannot observe torn multi-word pitch/volume/ADSR updates |

`voice_alloc(prio)` (`src/RESIDENT/audio/sound_voice_alloc.s`) scans round-robin from
`(last_voice + 1) % 24` for `lock == 0 && active == 0`, claims `lock = 1`, and re-verifies
`active == 0`. If all 24 hardware voices are occupied, pass 2 steals an active voice with
`v->prio >= req_prio` (lower numeric priority = higher importance), ranking victims by lowest
importance (`prio`), releasing state (`keyon == 0 && trig == 0`), and oldest `age`, then writing
`-1` into the evicted owner's handle. `voice_start()` and `voice_set_priority()` /
`voice_set_pitch()` / `voice_set_volume()` / `voice_key_off()` / `voice_release()` /
`sound_voice_set_mute_flag()` (`sound_voice_alloc.s`, `sound_voice_control.s`,
`sound_voice_mute.s`) elevate to `lock = 2` during multi-field updates, releasing the lock and
committing dirty/trigger bits in a single atomic 32-bit word store (`sw $00010700, 4(a0)`) or
restoring the saved lock byte inside the `jr $ra` branch delay slot (`sb v1, 4(v0)`).

On every VSync, `update_sound_and_sequences_vsync()` (registered at priority `0x20000` in
`src/RESIDENT/save/resident_replay_dir_and_media.c`) calls `sound_update()` -> `sound_flush_voices()`
before `seq_update()`. `sound_flush_voices()` (`src/RESIDENT/audio/sound_driver.c`) skips any slot
held at `lock == 2`, retires slots whose hardware `envx == 0` or `elapsed > timer`, and writes SPU
MMIO in strict hardware order: `KOFF`, then dirty voice parameters (`pitch`, `vol`, `adsr`, `ssa`),
then `KON`, then `EON` (reverb mask). Meanwhile, `MUSIC.DAT` CD-XA streams feed the SPU's hardware
CD mixer directly (`SPUCNT` bit 0) while DMA4 uploads transient ADPCM wavebanks during loading:

```timing
v1
title "24-voice SPU lock-byte mutation, CD-XA mixing, and VSync flush cadence"
caption "Main-thread callers elevate Voice.lock to 2 across multi-word mutations so the VSync handler (priority 0x20000) never flushes torn parameters."
unit "VSync ticks (16.67 ms NTSC / 20 ms PAL)"
lane "Main thread"
lane "VSync audio IRQ"
lane "SPU hardware + CD-XA"
span "Main thread" range=0.10..0.45 label="voice_alloc (lock=1)" fill=white
span "Main thread" range=0.45..0.80 label="voice_set_* (lock=2 -> 0)" fill=light
span "SPU hardware + CD-XA" range=0.00..2.00 label="Continuous 24-voice ADPCM + CD-XA mix" fill=white
event "VSync audio IRQ" at=1.00 label="VSync IRQ (prio 0x20000)"
span "VSync audio IRQ" range=1.00..1.35 label="sound_flush_voices: KOFF -> params -> KON -> EON" fill=solid
span "VSync audio IRQ" range=1.35..1.65 label="seq_update (SEQG ticks)" fill=light
span "Main thread" range=1.70..2.00 label="Next frame engine/SFX updates" fill=white
edge from="voice_set_* (lock=2 -> 0)" to="sound_flush_voices: KOFF -> params -> KON -> EON" label="lock=0 visible"
edge from="sound_flush_voices: KOFF -> params -> KON -> EON" to="Continuous 24-voice ADPCM + CD-XA mix" label="MMIO latch"
```

## `SEQG` 16-track sequencer and Bresenham fade bug

`g_seq_state` (724 B; `src/RESIDENT/audio/sound_driver.c`, `seq_control.c`, `seq_fade.c`,
`voice_pan.c`, `sound_tables.c`) manages active 16-track `GtosSequence` streams and 25 polyphonic
`GtosSeqSlot` entries feeding the 24 hardware voices:

- **NTSC / PAL tempo base:** `seq_open()` computes `step = 480,000,000 / rate` (`8,000,000` at
  60 Hz NTSC, `9,600,000` at 50 Hz PAL) so menu and UI sequences play at identical tempo in both
  regions.
- **Event opcodes (`seq_step_tracks()`):** Decodes MIDI-style 7-bit VLQ delta times across note-on
  (`0x80..0xFF` with quadratic velocity, 128-entry equal-power `voice_pan_table`, and 384-entry
  `voice_pitch_table` at 32 steps per semitone), 14-bit pitch bend (`0x40..0x7F`), 4-level
  short/long loops (`0x20..0x3F`, opcodes 1 and 2), program change (3), channel volume (4), pan
  (5), and 24-bit tempo (6).
- **Preserved fade bug (`seq_fade_tick()` in `src/RESIDENT/audio/seq_fade.c`):** Tests
  `if (f->err_dec < 0)` instead of `if (f->err < 0)`, leaving the Bresenham fractional correction
  branch unreachable ([findings.md](../findings.md#broken-bresenham-error-test-in-sequence-volume-fades)).

## Direct SPU DMA4, lock-byte pool, and `SEQG` pipeline

```mermaid
flowchart LR
    subgraph LOAD["Sample Upload & SPU RAM (512 KiB)"]
        CD_ADPCM["load_sequence_buffer_file: INST / ENGN ADPCM from CD-ROM"]
        DMA4["spu_dma_transfer (DMA4 0x1F8010C0, 64 B blocks + flush block on late discs) -> dma_wait_spu / spu_dma_complete"]
        SPURAM["SPU RAM: 0x1010.. bump allocator (16 B step); top up to 98,368 B reserved for 10 reverb presets"]
        CD_ADPCM --> DMA4 --> SPURAM
    end

    subgraph PRODUCERS["Main-thread & VSync Producers"]
        SEQG["SEQG 16-track sequencer (g_seq_state, 25 GtosSeqSlot): 7-bit VLQ, 128-entry pan, 384-entry pitch"]
        ENGN["ENGN dual-voice engine synth (engine_sound_update): on/off-throttle RPM crossfade"]
        SFX["Gameplay & UI SFX callers"]
    end

    subgraph POOL["24-Voice Lock-Byte Pool (g_sound_voice_state, 968 B; sound_voice_*.s)"]
        ALLOC["voice_alloc (round-robin + priority steal) -> lock = 1"]
        MUT["voice_start / voice_set_* -> lock = 2 -> atomic word store or delay-slot restore lock = 0"]
        ALLOC --> MUT
    end

    subgraph VSYNC["VSync Handler (update_sound_and_sequences_vsync, prio 0x20000)"]
        FLUSH["sound_flush_voices: skip lock == 2; retire envx == 0; write SPU MMIO strictly: KOFF -> dirty params -> KON -> EON"]
    end

    SEQG --> ALLOC
    ENGN --> ALLOC
    SFX --> ALLOC
    MUT --> FLUSH
    SPURAM -.->|"ADPCM SSA pointers"| FLUSH
```

Proof: `src/RESIDENT/audio/spu_init_hardware.c`, `src/RESIDENT/audio/spu_dma_transfer.c`, `src/RESIDENT/audio/sound_driver.c`, `src/RESIDENT/audio/seq_control.c`, `src/RESIDENT/audio/seq_fade.c`, `src/RESIDENT/audio/voice_pan.c`, `src/RESIDENT/audio/sound_tables.c`, `src/RESIDENT/audio/sound_voice_alloc.s`, `src/RESIDENT/audio/sound_voice_control.s`, `src/RESIDENT/audio/sound_voice_mute.s`, `src/RESIDENT/runtime/dma_wait.s`.
