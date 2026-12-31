# Streaming, compression, and asynchronous CD I/O

Gran Turismo 2 routes all post-boot disc access through a single asynchronous CD-ROM command VM
(`src/RESIDENT/cd/cd_stream_driver.c`) paired with a three-mode RFC 1951/1952 `gzip` decoder
(`src/RESIDENT/cd/inflate_tables.c`) and a headerless LZSS decompressor
(`src/RESIDENT/cd/lzss_decompress.c`). Together they unpack runtime overlays, car geometry, textures,
course packs, and localized text banks without stalling VSync or allocating a second full-file
staging buffer.

## Three-mode `inflateGzipStream()` architecture

`inflateGzipStream(struct InflateState *state)` (`src/RESIDENT/cd/inflate_tables.c`) implements
RFC 1951/1952 DEFLATE supporting stored, fixed-Huffman, and dynamic-Huffman blocks with a
1,536-entry linear Huffman node arena (12 KiB). Its 76-byte `InflateState` (`include/inflate.h`)
takes three optional callbacks (`poll`, `refill`, and `flush`), letting one decoder drive three
distinct execution models:

| Mode | Entry point | `poll` | `refill` | `flush` | Use case |
| --- | --- | --- | --- | --- | --- |
| Synchronous RAM | `load_overlay_with_callback()` (`src/RESIDENT/render/debug_text_and_gpu_utils.c`) | `0` | `0` | `0` | One-shot inflation of `GT2.OVL` overlays to `0x80010000` and `BOOT` TIM splash screens. |
| On-demand CD ring | `InflateCdStream()` / `InflateCdStreamWithBuffers()` (`src/RESIDENT/cd/load_gtzip_tim.c`, `src/RESIDENT/cd/sector_read.c`) | `0` | `cd_stream_refill_inflate_sector` | `0` | Streams 2,048 B sectors on demand from `cd_stream_driver.c`'s asynchronous ring buffer directly into destination RAM. |
| Stackful C coroutine | `inflate_stream_start()` / `inflate_stream_step()` (`src/RESIDENT/cd/inflate_stream.c`, `src/RESIDENT/cd/inflate_resume.c`) | `inflate_suspend` | `0` | `inflate_suspend_on_flush` | Frame-sliced multi-frame decompression (Arcade 3D car previews and textures at bounded per-frame byte budgets without stalling menu VSync). |

The bit-pump pulls 16-bit little-endian halfwords (`*in++`), skips the 10-byte gzip header plus
optional NUL-terminated `FNAME`, ignores `FEXTRA`/`FCOMMENT`/`FHCRC`, and leaves the trailing
8-byte `CRC32`/`ISIZE` unverified. LZ77 back-references copy byte by byte from
`out - matchDistance` up to 32,768 bytes back.

## Stackful coroutine decompression (`$sp` pivot + `setjmp`/`longjmp`)

Instead of rewriting the 1,058-instruction DEFLATE engine as an explicit resumable state machine,
`src/RESIDENT/cd/inflate_stream.c` allocates a 16 KiB `struct InflateWorkspace`:

| Workspace offset | Size | Field | Role |
| --- | ---: | --- | --- |
| `0x0000..0x004B` | 76 B | `InflateState` | Bit-pump cursors, output bounds, and coroutine callbacks |
| `0x004C..0x004F` | 4 B | Padding | 8-byte alignment |
| `0x0050..0x304F` | 12,288 B | Huffman node pool (`[1536]`) | Dynamic and fixed Huffman decode trees |
| `0x3050..0x3FFF` | 4,016 B | Private `stack[1004]` | Coroutine call stack (`$sp` pivoted to `&stack[1003]`) |

1. `inflate_stream_start()` stores the active pointer in `g_inflate_stream_state`, captures the
   caller context via `setjmp(g_inflate_caller_jmpbuf)`, and on `case 0` invokes
   `PSX_START_INFLATE(&workspace->stack[1003])` (`include/psx_intrinsics.h`), saving old `$sp` in
   `$v1` and installing the coroutine stack inside the `jal inflate_stream_worker` branch delay slot.
2. `inflate_suspend()` (invoked at five DEFLATE block/table checkpoints) and
   `inflate_suspend_on_flush()` (fired when `output == output_end`) save worker registers into
   `g_inflate_worker_jmpbuf` and yield via `longjmp(g_inflate_caller_jmpbuf, 1)`.
3. On subsequent frames, `inflate_stream_step()` (`src/RESIDENT/cd/inflate_resume.c`) switches back
   into `g_inflate_worker_jmpbuf`. After a flush yield, `output_end` advances by
   `inflate_output_size` while `output` continues monotonically across the flat destination buffer,
   keeping the entire 32 KiB LZ77 history directly addressable without a separate ring copy.
4. When `inflateGzipStream()` returns, `inflate_stream_worker()` zeroes `g_inflate_stream_state`
   and returns `2` through `longjmp(g_inflate_caller_jmpbuf, 2)`.

```mermaid
flowchart LR
    subgraph MODES["Three modes of inflateGzipStream (src/RESIDENT/cd/inflate_tables.c)"]
        SYNC["Sync RAM: load_overlay_with_callback (poll=0, refill=0, flush=0) → GT2.OVL to 0x80010000"]
        RING["On-demand CD ring: InflateCdStream (refill=cd_stream_refill_inflate_sector) ← g_cd_stream_state 8/16-sector ring"]
        CORO["Incremental coroutine: inflate_stream_start / inflate_stream_step (poll=inflate_suspend, flush=inflate_suspend_on_flush)"]
    end

    subgraph WORK["16 KiB InflateWorkspace (src/RESIDENT/cd/inflate_stream.c)"]
        WS_META["InflateState (76 B) + pad (4 B) + Huffman pool[1536] (12,288 B)"]
        WS_STACK["Private stack[1004] (4,016 B; $sp pivoted to &stack[1003] in jal delay slot)"]
    end

    subgraph STEP["Frame-sliced coroutine handoff (setjmp / longjmp)"]
        START["Frame 0: inflate_stream_start → setjmp(g_inflate_caller_jmpbuf) → pivot $sp → inflate_stream_worker"]
        DEC["inflateGzipStream runs on private 4,016 B stack over flat output buffer (keeps 32 KiB LZ77 history)"]
        YIELD["inflate_suspend (5 checkpoints) or inflate_suspend_on_flush (output == output_end) → longjmp(caller, 1)"]
        NEXT["Next frame: inflate_stream_step → longjmp(g_inflate_worker_jmpbuf, 1); flush advances output_end"]
        DONE["Stream end: g_inflate_stream_state = 0 → longjmp(g_inflate_caller_jmpbuf, 2) → return 1"]
        START --> DEC --> YIELD --> NEXT --> DEC
        DEC --> DONE
    end

    CORO --> START
    WS_META --- DEC
    WS_STACK --- START
```

## Companion headerless LZSS (`lzss_decompress()`)

`src/RESIDENT/cd/lzss_decompress.c` implements a separate LSB-first flag-byte LZSS decompressor
(bit `0` literal, bit `1` length `3..258` with 2-byte short distance `1..128` or 3-byte long
distance `1..32,768`). Whenever `distance >= 4`, the copy inner loop uses unaligned 32-bit
`PSX_READ_U32_UNALIGNED` / `PSX_WRITE_U32_UNALIGNED` (`lwr`/`lwl` + `swr`/`swl`) transfers. It
unpacks `OVL5_MOVIE`'s planar MDEC DC planes (`src/OVL5_MOVIE/movie_loop.c`) and compressed Arcade
lists (`src/OVL2_ARCADE/car/arcade_list.c`).

## Asynchronous CD streaming driver (`g_cd_stream_state`)

`src/RESIDENT/cd/cd_stream_driver.c` drives `g_cd_stream_state` (364 B) through `CdSyncCallback()`,
`CdReadyCallback()`, and a VSync hook (`cd_stream_vsync_update` at priority `0x30000`), pulling
sector payloads via `CdGetSector()` / `cd_get_sector()` (`src/RESIDENT/cd/cd_get_sector.s`).

A 10-entry bytecode command table (`cd_stream_sequence_table[10]`) sequences TOC reads (`[1]`),
pause (`[2]`), CD-DA playback (`[3]`/`[4]`), XA ADPCM and FMV `CdlReadS` (`[5]`/`[6]`), data
`CdlReadN` (`[7]`/`[8]`), and `CdlSeekL` (`[9]`). Setting `CdlModeSize1 (0x20)` delivers
2,340-byte raw sectors carrying 12-byte MSF+XA subheaders before each 2,048-byte payload.
`cd_stream_ready_callback` reads the 12-byte header, converts BCD MSF to LBA
(`cd_position_to_lba()`), resets the 8-VSync watchdog, and invokes the active sector callback:

- **Ring-buffer mode (`ConfigureCdStreamWindow()`, `src/RESIDENT/render/resident_font_and_math.c`,
  `src/RESIDENT/render/debug_text_and_gpu_utils.c`):** Writes 512 words into each ring slot
  (`16 × 2,048 = 32` KiB on `japan/arcade`, `8 × 2,048 = 16` KiB on the five later discs), pauses
  the drive (`sequence 2`) when full, and triggers immediate re-seek (`sequence 8`) on any LBA
  mismatch. `cd_stream_refill_inflate_sector()` consumes sectors atomically via `cd_stream_pop_sector`
  and `cd_stream_wait_for_sector`, re-issuing `sequence 8` as soon as ring slots free up.
- **Linear byte-seek mode (`cd_stream_buffer_sector_callback`, `src/RESIDENT/runtime/runtime_hooks_tail.c`):**
  Discards leading words for sub-sector byte seeks (`cd_stream_seek_bytes()`) and copies directly
  into the destination buffer.

Volume lookups in `src/RESIDENT/cd/volume_directory.c` (`volume_read_file()`,
`volume_inflate_file()`, `volume_read_at_offset()`, `volume_inflate_at_offset()`) use fallthrough
sector-to-byte thunks (`PSX_SECTOR_TO_BYTES_A1` in `include/psx_thunks.h`) to widen 2 KiB sector
indices by `<< 11` in zero extra stack frames. Drive lid opens (`CdlStatShellOpen`) or more than 10
repeated `CdlGetlocL` reads reset the VM to TOC re-read. `cd_stream_play_track`
(`src/RESIDENT/cd/cd_stream_table.c`) plays `MUSIC.DAT` XA tracks at 2× speed (`0xC0`) in Japan
versus 1× speed (`0x40`) in North America and Europe.

Proof: `src/RESIDENT/cd/inflate_tables.c`, `src/RESIDENT/cd/inflate_stream.c`, `src/RESIDENT/cd/inflate_resume.c`, `src/RESIDENT/cd/lzss_decompress.c`, `src/RESIDENT/cd/cd_stream_driver.c`, `src/RESIDENT/cd/cd_stream_seek.c`, `src/RESIDENT/cd/cd_stream_table.c`, `src/RESIDENT/cd/volume_directory.c`, `src/RESIDENT/render/resident_font_and_math.c`, `include/psx_intrinsics.h`, `include/psx_thunks.h`.
