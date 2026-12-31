# Full-motion movie playback

`OVL5_MOVIE` (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `movie_loop.c`, `movie_player.c`,
`movie_ring.c`) is a compact 8.4 KiB overlay that streams 24-bit MDEC full-motion video with
hardware CD-XA ADPCM audio (`mode = 0xC0`, `file = 1`, `channel = 7`) from `STREAM.DAT`
(`g_movie_base_lba`, indexed by `g_movie_sector_offsets[]` in `src/RESIDENT/menu/timed_state.c`). The
same three core C modules (`movie_loop.c`, `movie_player.c`, `movie_ring.c`) are also linked into
`OVL2_ARCADE` to play 112×96 course-preview thumbnails on the Arcade track-selection screen.

## Ring buffer geometry and the Europe Arcade split

Every custom FMV sector carries a 32-byte header (magic `0x0160`, custom type `"IS"` / `0x5349`)
followed by 504 words (2,016 bytes) of compressed frame bitstream. To keep overlay BSS near 564 KiB
while giving Europe's 25 fps opening movie ~20% higher per-frame bitrate headroom,
`g_movie_ring_mem` (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `include/gt2_race_config.h`) alters its
slot partition exclusively on `europe/arcade` (`SCES-02380`):

| Build set | `GT2_MOVIE_RING_SLOTS` | Max chunks / frame (× 2,016 B) | `GT2_MOVIE_RING_FRAME_BYTES` | Total ring size |
| --- | ---: | ---: | ---: | ---: |
| US Arcade/Sim, JP Arcade/Sim, Europe Sim (`SCES-12380`) | 32 | 9 | 18,144 B | 580,608 B (`0x8DC00`) |
| Europe Arcade (`SCES-02380`) only (`GT2_LOCALE_EU && GT2_DISC_ARCADE`) | 26 | 11 | 22,176 B | 576,576 B (`0x8CC60`) |

Alongside the sector ring, `psx_movie_loop.cpp` statically allocates two 128 KiB ping-pong
run-level (RL) MDEC input buffers (`g_movie_rl_buf0` and `g_movie_rl_buf1`) and a 24 KiB slice
buffer split into two 12 KiB ping-pong MDECout vertical slice buffers (exact size for a 24-bit
16-pixel-wide × 256-line slice: `256 * 12 * 4 = 12,288` bytes).

## Custom LZSS DC + GTE `LZCR` bitstream decoder

Instead of calling Sony's `DecDCTvlc`, `mdec_decode_bitstream()` (`src/OVL5_MOVIE/movie_loop.c`)
unpacks a custom two-stage frame stream:

1. **Planar `gtzip` DC coefficients:** Reads the 10-byte frame header (`out_words / 2`, MDEC header
   word, width, height, compressed DC byte count), decompresses split high/low DC planes onto the
   stack via `lzss_decompress()` (`__builtin_alloca(blocks * 2)`), and interleaves
   `(*dc_hi++ << 8) | *dc_lo++` across all six 8×8 blocks of each macroblock.
2. **GTE-accelerated AC VLC:** Shifts the 32-bit bitstream into COP2 `LZCS` (`mtc2 $reg, $30`).
   Leading `1` bits decode `10x` to EOB (`0xFE00`), `110` to `+1`, and `111` to `-1` inline;
   leading `0` runs read COP2 `LZCR` (`mfc2 $reg, $31`) to index `g_mdec_vlc_table[11][64]` (with
   `lz == 5` decoding a 6+16-bit raw escape) and pad the tail with `0xFE00`.

## Concurrent DMA pipelining and CD/MDEC bus arbitration

```mermaid
flowchart LR
    CD["CD Ready IRQ (movie_sector_cb): read 2,048 B sector into g_movie_ring_mem"] -->|"slice.state == 0 (MDEC active)"| DEF["Defer sector (ring.flags |= 8) -> drained by movie_dct_out_cb between 12 KiB slices"]
    CD -->|"slice.state != 0"| ENQ["movie_ring_read_sector -> mark frame ready"]
    ENQ --> DEQUEUE["movie_ring_dequeue (keeps slot pinned) -> mdec_decode_bitstream into rl_buf[next]"]
    DEQUEUE --> REL["movie_ring_release (frees slot only after CPU VLC finishes)"]
    DEQUEUE -->|"overlapped in movie_player_decode_then_vlc"| MDEC["DecDCTin (DMA0) + DecDCTout (DMA1) on rl_buf[prev] -> 12 KiB ping-pong slices -> processTextureRect (DMA2 VRAM)"]
```

`movie_player_decode_then_vlc()` (`src/OVL5_MOVIE/movie_player.c`) overlaps CPU bitstream decoding
with hardware MDEC and GPU transfers: it launches `DecDCTin` and `DecDCTout` on the previously
decoded RL buffer, swaps `rl_buf[0]` / `rl_buf[1]`, and runs CPU VLC decoding for frame `N + 1`
while DMA0, DMA1, and DMA2 stream vertical 16-pixel slices of frame `N` into VRAM.

Because `CdGetSector()` stalls on CD DMA while MDECout and GPU `processTextureRect()` contend for
the main bus, `movie_sector_cb` defers incoming sectors (`ring.flags |= 8`) whenever an MDEC slice
is active (`slice.state == 0`), and `movie_dct_out_cb` drains the deferred sector in the window
between consecutive 12 KiB slices. In `src/OVL5_MOVIE/movie_ring.c`, `movie_ring_dequeue()`
advances the read cursor without releasing the slot, and `movie_ring_release()` decrements the
occupied counter only after CPU VLC completes so CD reads never overwrite an in-flight frame.

## Movie tracks, 24-bit VRAM paging, timeout recovery, and PAL truncation

`psxMovieLoop` (`src/OVL5_MOVIE/psx_movie_loop.cpp`) inherits directly from `psxViewLoop` (the only
view class bypassing `psxViewLoopDoubleBuffer`) to control 24-bit VRAM display paging directly
(`(x * 3) >> 1` halfword coordinates):

| Entry point | Track | Buffers | VRAM origins (24-bit halfwords) | Cadence | Skippable | Notes |
| --- | ---: | ---: | --- | --- | --- | --- |
| `play_opening_movie()` | 24 | 3 | `(0,0), (480,0), (0,256)` | 30 / 25 fps (`interval = 2`) | Yes (`START`) | 320 px 24-bit interlaced; unblanks on first presented frame; Y offset 24 NTSC / 12 PAL (`GT2_OPENING_MOVIE_OFF_Y`) |
| `play_ending_movie_1()` | 25 | 2 | `(0,0), (0,256)` (960 hw wide) | 15 / 12.5 fps (`interval = 4`) | No | 640 px 24-bit interlaced; Arcade clear (NTSC) or GT World (EU) |
| `play_ending_movie_0()` | 26 | 2 | `(0,0), (0,256)` (960 hw wide) | 15 / 12.5 fps (`interval = 4`) | No | 640 px 24-bit non-interlaced; GT World on NTSC only (`GT2_HAS_SECOND_ENDING = 0` omits Track 26 on PAL) |

If playback stalls for `GT2_MOVIE_TIMEOUT_FRAMES` (900 NTSC / 750 PAL frames, or 15 seconds),
`on_movie_error()` pauses the stream and issues CD command 6 (`filtered_read_s` resume) to re-seek
and continue playback.

Proof: `src/OVL5_MOVIE/psx_movie_loop.cpp`, `src/OVL5_MOVIE/movie_loop.c`, `src/OVL5_MOVIE/movie_player.c`, `src/OVL5_MOVIE/movie_ring.c`, `src/RESIDENT/menu/timed_state.c`, `include/gt2_race_config.h`, `include/gt2_hud_layout.h`, `include/gt2_timing.h`.
