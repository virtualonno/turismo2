# Streaming, Compression, and Asynchronous CD I/O

Gran Turismo 2 routes all post-boot disc access through a single asynchronous CD-ROM command VM (`src/RESIDENT/cd_stream_driver.c`) paired with a unified RFC 1951/1952 gzip decoder (`src/RESIDENT/inflate_tables.c`) and a headerless LZSS decompressor (`src/RESIDENT/lzss_decompress.c`).

## Three-Mode `inflateGzipStream` Architecture

`inflateGzipStream(struct InflateState *state)` (`src/RESIDENT/inflate_tables.c`) is a complete RFC 1951/1952 decoder supporting stored, fixed-Huffman, and dynamic-Huffman DEFLATE blocks with a 1,536-entry linear Huffman node arena (`12` KiB). Its 76-byte `InflateState` (`include/inflate.h`) accepts three optional callbacks — `poll`, `refill`, and `flush` — allowing one decoder to serve three modes:

| Mode | Entry Point | `poll` | `refill` | `flush` | Use Case |
| --- | --- | --- | --- | --- | --- |
| Synchronous RAM | `load_overlay_with_callback` (`src/RESIDENT/debug_text_and_gpu_utils.c`) | `0` | `0` | `0` | One-shot inflation of `GT2.OVL` overlays to `0x80010000` and `BOOT` TIM splash screens. |
| On-demand CD ring | `InflateCdStream` / `InflateCdStreamWithBuffers` (`src/RESIDENT/load_gtzip_tim.c`, `src/RESIDENT/sector_read.c`) | `0` | `cd_stream_refill_inflate_sector` | `0` | Streams 2,048 B sectors on demand from `cd_stream_driver.c`'s asynchronous ring buffer while inflating directly to destination RAM. |
| Stackful C coroutine | `inflate_stream_start` / `inflate_stream_step` (`src/RESIDENT/inflate_stream.c`, `src/RESIDENT/inflate_resume.c`) | `inflate_suspend` | `0` | `inflate_suspend_on_flush` | Incremental multi-frame decompression (e.g., Arcade car models and textures at `6,096` or `10,192` bytes per frame without stalling UI VSync). |

The bit-pump pulls 16-bit halfwords (`*in++`), skips the 10-byte gzip header plus optional NUL-terminated `FNAME`, ignores `FEXTRA`/`FCOMMENT`/`FHCRC`, and leaves the trailing 8-byte `CRC32`/`ISIZE` unverified. Back-references copy byte-by-byte from `out - matchDistance` up to `32,768` bytes back.

## Stackful Coroutine Decompression (`$sp` Pivot + `setjmp`/`longjmp`)

Rather than rewriting the DEFLATE decoder as an explicit resumable state machine, `src/RESIDENT/inflate_stream.c` uses a 16 KiB `struct InflateWorkspace` (`76` B `InflateState`, `4` B pad, `12,288` B Huffman pool, and `4,016` B private `stack[1004]`):

1. `inflate_stream_start()` stores the active pointer in `g_inflate_stream_state`, captures the host context with `setjmp(g_inflate_caller_jmpbuf)`, and on `case 0` pivots `$sp` (`$29`) onto `&workspace->stack[1003]` inside the `jal inflate_stream_worker` branch delay slot.
2. `inflate_suspend()` (called at five DEFLATE block/table checkpoints) and `inflate_suspend_on_flush()` (fired whenever `output == output_end`) snapshot worker state into `g_inflate_worker_jmpbuf` and yield back via `longjmp(g_inflate_caller_jmpbuf, 1)`.
3. On each subsequent frame, `inflate_stream_step()` (`src/RESIDENT/inflate_resume.c`) swaps back into `g_inflate_worker_jmpbuf`. Upon resuming from a flush yield, `output_end` advances by `inflate_output_size` while `output` continues monotonically across the flat output buffer, keeping the full 32 KiB LZ77 history directly addressable with zero sliding-window copy buffer.
4. When `inflateGzipStream()` returns, `inflate_stream_worker()` zeroes `g_inflate_stream_state` and exits permanently with `longjmp(g_inflate_caller_jmpbuf, 2)`.

## Companion Headerless LZSS (`gtzip_decompress`)

`src/RESIDENT/lzss_decompress.c` implements a separate fast LSB-first flag-byte LZSS decompressor (bit `0` = literal, bit `1` = length `3..258` + 2-byte `1..128` or 3-byte `1..32768` distance, with unaligned 4-byte `lwr`/`lwl` + `swr`/`swl` copy loops when `distance >= 4`). It unpacks `OVL5_MOVIE` MDEC DC coefficient planes (`src/OVL5_MOVIE/movie_loop.c`) and compressed Arcade lists (`src/OVL2_ARCADE/arcade_list.c`).

## Asynchronous CD Streaming Driver (`g_cd_stream_state`)

`src/RESIDENT/cd_stream_driver.c` manages `g_cd_stream_state` (`364` B) via `CdSyncCallback`, `CdReadyCallback`, and a VSync hook (`cd_stream_vsync_update` at priority `0x30000`), pulling sector payloads exclusively through `CdGetSector` / `cd_get_sector` (`src/RESIDENT/cd_get_sector.s`):

- **Bytecode command VM (`cd_stream_sequence_table[10]`):** Orchestrates TOC reads (`[1]`), pause (`[2]`), CD-DA playback (`[3]/[4]`), XA ADPCM / FMV `CdlReadS` (`[5]/[6]`), data `CdlReadN` (`[7]/[8]`), and `CdlSeekL` (`[9]`).
- **2,340-byte raw sector framing:** Setting `CdlModeSize1 (0x20)` delivers 12-byte MSF+XA subheaders before each 2,048-byte payload. `cd_stream_ready_callback` reads the 12-byte header, converts BCD MSF to LBA (`cd_position_to_lba`), resets the 8-VSync watchdog, and invokes the active sector callback:
  - **Ring-buffer mode (`bufferCdStreamSector`, `src/RESIDENT/debug_text_and_gpu_utils.c`):** Writes 512 words into the ring slot (`16 × 2,048 = 32` KiB on `japan/arcade`, `8 × 2,048 = 16` KiB on the other five discs), pauses the drive (`sequence 2`) when full, and triggers immediate re-seek (`sequence 8`) on any sector mismatch. `cd_stream_refill_inflate_sector()` consumes sectors atomically via `cd_stream_pop_sector` and `cd_stream_wait_for_sector` (`cd_stream_pop_sector_body()` / `cd_stream_wait_for_sector_body()` in `src/RESIDENT/runtime_hooks.c`), transparently issuing `sequence 8` to resume streaming whenever space reopens.
  - **Linear seek mode (`cd_stream_buffer_sector_callback`, `src/RESIDENT/runtime_hooks_tail.c`):** Discards leading words for sub-sector byte seeks (`cd_stream_seek_bytes`) and copies directly into a target buffer.
- **Recovery and regional XA rate:** Drive lid opens (`CdlStatShellOpen`) or `> 10` repeated `CdlGetlocL` reads reset the VM to TOC re-read. `cd_stream_play_track` (`src/RESIDENT/cd_stream_table.cpp`) plays `music.dat` XA tracks at `2×` speed (`0xC0`) in Japan versus `1×` speed (`0x40`) in North America and Europe.
