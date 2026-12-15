# Full-Motion Movie Playback (`OVL5_MOVIE`)

`OVL5_MOVIE` (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `movie_loop.c`, `movie_player.c`, `movie_ring.c`) is a compact 8.4 KiB overlay that streams 24-bit MDEC full-motion video with hardware CD-XA ADPCM audio (`mode = 0xC0`, `file = 1`, `channel = 7`) from `stream.dat` (`g_movie_base_lba`, indexed by `g_movie_sector_offsets[]` in `src/RESIDENT/timed_state.c`).

## Ring Buffer Geometry and the Europe Arcade Split

Every custom FMV sector carries a 32-byte header (magic `0x0160`, custom type `"IS"` / `0x5349`) followed by **504 words (`2,016` bytes)** of compressed frame bitstream. To keep BSS usage near `~564` KiB while giving Europe's 25 fps opening movie ~20% more per-frame bitrate headroom, `g_movie_ring_mem` (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `include/gt2_race_config.h`) changes its slot split specifically on `europe/arcade` (`SCES-02380`):

| Build Set | Ring Slots | Max Chunks / Frame (`× 2,016` B) | Slot Size | Total Ring Size |
| --- | ---: | ---: | ---: | ---: |
| US Arcade/Sim, JP Arcade/Sim, **Europe Sim (`SCES-12380`)** | `32` | `9` | `18,144` B | `580,608` B (`0x8DC00`) |
| **Europe Arcade (`SCES-02380`) only** (`GT2_LOCALE_EU && GT2_DISC_ARCADE`) | `26` | `11` | `22,176` B | `576,576` B (`0x8CC60`) |

Alongside the sector ring, `psx_movie_loop.cpp` statically allocates two 128 KiB ping-pong run-level (RL) MDEC input buffers (`g_movie_rl_buf0` and `g_movie_rl_buf1`) and a 24 KiB slice buffer split into two 12 KiB ping-pong MDECout vertical slice buffers (exact size for a 24-bit 16-pixel-wide × 256-line slice: `256 × 12 × 4 = 12,288` bytes).

## Custom LZSS DC + GTE `LZCR` Bitstream Decoder

Rather than calling Sony's `DecDCTvlc`, `mdec_decode_bitstream()` (`src/OVL5_MOVIE/movie_loop.c`) unpacks a custom two-stage frame stream:

1. **Planar LZSS DC coefficients:** Reads the 10-byte frame header (`out_words/2`, MDEC header word, width, height, compressed DC byte count), decompresses split high/low DC planes onto the stack with `gtzip_decompress(__builtin_alloca(blocks * 2), ...)`, and interleaves `(*dc_hi++ << 8) | *dc_lo++` across all `6` 8×8 blocks per macroblock.
2. **GTE-accelerated AC VLC:** Shifts the 32-bit bitstream into COP2 `LZCS` (`mtc2 $reg, $30`). Leading `1` bits decode `10x` -> EOB (`0xFE00`), `110` -> `+1`, `111` -> `-1` inline; leading `0` runs read COP2 `LZCR` (`mfc2 $reg, $31`) to index `g_mdec_vlc_table[11][64]` (with `lz == 5` decoding a 6+16-bit raw escape) and pad the tail with `0xFE00`.

## Concurrent DMA Pipelining and Bus Arbitration

- **CPU/MDEC overlap (`movie_player_decode_then_vlc()`):** Launches hardware `DecDCTin` / `DecDCTout` on the previously decoded RL buffer, immediately swaps `rl_buf[0] <-> rl_buf[1]`, and runs CPU VLC decoding for the next frame while MDEC (`DMA0`/`DMA1`) and VRAM uploads (`DMA2`) stream the current frame in vertical 16-pixel slices.
- **CD vs. MDEC/GPU arbitration (`src/OVL5_MOVIE/movie_player.c`):** Because `CdGetSector` stalls on CD DMA while MDECout and GPU `processTextureRect` contend for the bus, `movie_sector_cb` defers incoming sectors (`ring.flags |= 8`) whenever an MDEC slice is active (`slice.state == 0`); `movie_dct_out_cb` drains the deferred sector cleanly between consecutive 12 KiB slices.
- **Two-phase ring ownership (`src/OVL5_MOVIE/movie_ring.c`):** `movie_ring_dequeue()` advances the read index without freeing the slot; `movie_ring_release()` decrements the occupied count only after CPU VLC finishes, preventing CD overwrites.

## Movie Tracks, VRAM Paging, and PAL Truncation

`psxMovieLoop` inherits directly from `psxViewLoop` (the only view class that bypasses `psxViewLoopDoubleBuffer`) so it can manage custom 24-bit VRAM paging (`(x * 3) >> 1` halfword coordinates):

| Entry Point | Track | Buffers | VRAM Origins (24-bit Halfwords) | Cadence | Skippable | Notes |
| --- | ---: | ---: | --- | --- | --- | --- |
| `play_opening_movie` | `24` | `3` | `(0,0), (480,0), (0,256)` | `30` / `25` fps (`interval = 2`) | Yes (`START`) | 320px 24-bit interlaced; unblanks on first presented frame. |
| `play_ending_movie_1` | `25` | `2` | `(0,0), (0,256)` (`960` hw wide) | `15` / `12.5` fps (`interval = 4`) | No | 640px 24-bit interlaced; Arcade clear (NTSC) or GT World (EU). |
| `play_ending_movie_0` | `26` | `2` | `(0,0), (0,256)` (`960` hw wide) | `15` / `12.5` fps (`interval = 4`) | No | 640px 24-bit non-interlaced; GT World on NTSC only (omitted on EU). |

If playback stalls for `GT2_MOVIE_TIMEOUT_FRAMES` (`900` NTSC / `750` PAL = 15 seconds), `on_movie_error()` pauses the stream and issues CD command `6` (`filtered_read_s` resume) to re-seek and recover.
