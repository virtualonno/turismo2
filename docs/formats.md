# Binary formats and disc containers

Gran Turismo 2's six retail discs store executable overlays, game assets, streaming video, audio
banks, packed parameter databases, and memory-card saves in custom compact containers read directly
by the resident kernel and overlays. Only the 47 executables are rebuilt here; external disc
archives remain on the reader's retail media.

## Disc layout (`GRANTURISMO2`)

Each MODE2/2352 retail disc carries:
- `SYSTEM.CNF` (`BOOT = cdrom:\SC*_*;1`, `TCB = 4`, `EVENT = 10`, `STACK = 801FFF00`).
- The main PS-X executable (`SCUS_944.55`, `SCUS_944.88`, `SCPS_101.16`, `SCPS_101.17`,
  `SCES_023.80`, or `SCES_123.80`), packing `BOOT` (`0x80010000..pc0`) followed by `RESIDENT`
  (`pc0..end`), zero-padded to a 2 KiB CD sector boundary.
- `GT2.OVL`: compressed container of the six runtime overlays (`OVL0_RACE`..`OVL5_MOVIE`).
- `GT2.VOL`: hierarchical virtual filesystem holding car models, textures, tracks, localized text
  tables, replays, menus, and sound banks (`g_volume_base_lba`).
- `MUSIC.DAT`: interleaved CD-XA background music tracks indexed by `g_music_data_table[21]`
  (`src/RESIDENT/audio/bgm_table.c`).
- `STREAM.DAT`: interleaved CD-XA audio and custom `"IS"` MDEC video tracks (`g_movie_base_lba`,
  indexed by `g_movie_sector_offsets`).

## `GT2.OVL` overlay container

`GT2.OVL` starts with a 48-byte (`0x30`-byte) little-endian directory (`g_overlay_archive_table`
in `src/RESIDENT/boot/overlay_dispatch.c`) of six `(uint32_t offset, uint32_t compressed_size)` pairs:

```bytefield
v1
bytes 48 endian=little title="GT2.OVL 48-byte overlay directory header"
caption "Six 8-byte (offset, compressed_size) records at 0x00..0x2F precede the 4-byte-aligned gzip -9 overlay streams starting at 0x30."
field name="slot 0 (OVL0_RACE)" offset=0x00 size=8 type="{u32 off, u32 sz}" fill=solid
field name="slot 1 (OVL1_TITLE)" offset=0x08 size=8 type="{u32 off, u32 sz}" fill=light
field name="slot 2 (OVL2_ARCADE)" offset=0x10 size=8 type="{u32 off, u32 sz}" fill=white
field name="slot 3 (OVL3_CARPREP)" offset=0x18 size=8 type="{u32 off, u32 sz}" fill=light
field name="slot 4 (OVL4_GTMENU)" offset=0x20 size=8 type="{u32 off, u32 sz}" fill=white
field name="slot 5 (OVL5_MOVIE)" offset=0x28 size=8 type="{u32 off, u32 sz}" fill=light
```

| Offset | Size | Field | Semantics |
| --- | ---: | --- | --- |
| `0x00..0x2F` | 48 B | `entries[6]` | Six `(offset, compressed_size)` pairs for slots 0 (`OVL0_RACE`) through 5 (`OVL5_MOVIE`) |
| `0x30..end` | ~285–290 KiB | `streams[6]` | Six standard RFC 1952 `gzip -9` streams (`FLG = 0x00`, `XFL = 2`, `OS = 3` Unix), each zero-padded to a 4-byte boundary; all 36/36 streams and 6/6 `GT2.OVL` containers reproduce bit-for-bit under 1993 Unix GNU `gzip 1.2.4` (including `japan/arcade` `OVL0_RACE.bin`'s EOF `fill_window`/`longest_match` signature) |

| Slot | Overlay | Role |
| ---: | --- | --- |
| 0 | `OVL0_RACE` | 3D race engine, physics, AI, HUD, replays, post-race menus |
| 1 | `OVL1_TITLE` | Title screen, attract mode, options, language select, save load |
| 2 | `OVL2_ARCADE` | Arcade Mode 1P/2P/Time Trial menus, records, Goodies |
| 3 | `OVL3_CARPREP` | Arcade-to-race car/color/opponent preparation bridge |
| 4 | `OVL4_GTMENU` | Gran Turismo Mode map, dealerships, garage, tuning, events, licenses |
| 5 | `OVL5_MOVIE` | Full-motion MDEC movie player |

Why `BOOT` + `OVL0`–`OVL5` instead of `OVL0`–`OVL6`: `GT2.OVL`'s 48-byte `entries[6]` table and
`src/RESIDENT/boot/overlay_dispatch.c` (`struct OverlayArchive` and `s_overlay_default_entries[6]`)
index strictly slots `0..5`. The one-shot `BOOT` program is linked directly into the prefix of each
main PS-X executable (`0x80010000..pc0`) ahead of `RESIDENT` and is overwritten by `GT2.OVL`
overlays once initialization finishes, so it never occupies an `OVL` index inside `GT2.OVL`.

On retail 2 MiB consoles, `overlay_load_by_index_body()` (entered via the `overlay_load_by_index`
thunk) reads the full `GT2.OVL` synchronously into
`_edata` via `cd_stream_seek_sector` and inflates the selected slot into `0x80010000` with
`load_overlay_with_callback()`; on 8 MiB devkits, `boot_load_gt2_overlay()` caches `GT2.OVL` in
extended heap RAM (`0x80200000+`).

## `GT2.VOL` virtual filesystem (`"GTFS    "`)

During startup, `BOOT` (`src/BOOT/boot_volume_directory.c`, `src/BOOT/boot_archive_path.c`) reads
`GT2.VOL`'s header and packed offset table into `RESIDENT`'s `g_volume_directory`
(`src/RESIDENT/cd/volume_directory.c`, 40 KiB on `japan/arcade` or 48 KiB on the five later discs)
while staging the temporary 768 KiB `BootEntry` filename tree in `g_boot_volume_work_entries`:

| Offset | Size | Field | Semantics |
| --- | ---: | --- | --- |
| `0x00` | 8 B | `signature[8]` | ASCII magic `"GTFS    "` |
| `0x08` | 2 B | `offset_count` | Number of entries in `offsets[]` |
| `0x0A` | 2 B | `entry_count` | Directory entry count |
| `0x0C` | 4 B | `reserved` | Header padding |
| `0x10..end` | Variable | `offsets[]` | Packed byte/sector offsets (`sector = offset >> 11`, `size = (offsets[i+1] & ~2047U) - offsets[i]`) |

Directory nodes (`struct BootEntry`, 32 bytes: `uint32_t offset`, `uint16_t index`, `uint8_t flags`,
`char name[25]`) resolve hierarchical paths via `boot_resolve_archive_path()` (for example
`"/crsmap"`, `"/.text/data-race.txd"`, `"/carparam/gtmode_race.dat.gz"`). Once `BOOT` populates
`g_volume_file_indices[]` and the sorted range tables (`volume_find_pair_by_key()`), the filename
tree is discarded and every runtime read indexes `g_volume_directory.offsets[index]` directly.

### 30-bit five-character car code packing

Car and wheel identifiers (`src/RESIDENT/car/resident_car_settings.c`, `encode_five_character_code()`
and `decode_five_character_code()`) pack five ASCII characters from the 37-character alphabet
`"-0123456789abcdefghijklmnopqrstuvwxyz"` (`0 = '-'`, `1..10 = '0'..'9'`, `11..36 = 'a'..'z'`,
case-insensitive on encode via `boot_build_case_insensitive_char_map()` in `src/BOOT/boot_core.c`) at 6 bits
per character into a single 30-bit unsigned integer, enabling integer binary search across
`g_volume_range_table` and the 31-table car parameter database (`src/RESIDENT/car/packed_table.c`):

```bitfield
v1
word bits=32 endian=little title="30-bit five-character car and wheel identifier"
caption "Each character occupies a 6-bit index into g_five_character_decode_table ('-' = 0, '0'..'9' = 1..10, 'a'..'z' = 11..36); bits 30..31 are zero."
field name="c4 (char 4)" bits=0..5 role="6-bit idx" fill=white
field name="c3 (char 3)" bits=6..11 role="6-bit idx" fill=light
field name="c2 (char 2)" bits=12..17 role="6-bit idx" fill=white
field name="c1 (char 1)" bits=18..23 role="6-bit idx" fill=light
field name="c0 (char 0)" bits=24..29 role="6-bit idx" fill=solid
field name="unused (0)" bits=30..31 role="zero" fill=hatch
```

**Constructed worked trace (`"gb74n"` from `g_gtmenu_excluded_car_codes` in `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`):**

1. **Encode (`encode_five_character_code("gb74n")`):** Look up each character in
   `g_car_code_ascii_lookup[ch - 32]`: `'g' -> 17 (0x11)`, `'b' -> 12 (0x0C)`, `'7' -> 8 (0x08)`,
   `'4' -> 5 (0x05)`, `'n' -> 24 (0x18)`. Shift and OR:
   `(17 << 24) | (12 << 18) | (8 << 12) | (5 << 6) | 24 = 0x11000000 | 0x00300000 | 0x00008000 | 0x00000140 | 0x00000018 = 0x11308158` (`288,391,512`).
2. **Decode (`decode_five_character_code(0x11308158)`):** Five iterations extract `code & 0x3F`
   from right to left (`i = 4..0`) and shift right by 6: `24 -> 'n'`, `5 -> '4'`, `8 -> '7'`,
   `12 -> 'b'`, `17 -> 'g'`, NUL-terminating `out[5] = 0` to recover `"gb74n"`.

## Compression formats: `gzip` (RFC 1951/1952) and `gtzip` LZSS

- **RFC 1952 `gzip` (`src/RESIDENT/cd/inflate_tables.c`, `src/RESIDENT/cd/inflate_stream.c`):**
  `inflateGzipStream()` pulls 16-bit halfwords, skips the 10-byte gzip header plus optional
  NUL-terminated `FNAME`, leaves trailing `CRC32`/`ISIZE` unchecked, and decodes stored,
  fixed-Huffman, and dynamic-Huffman blocks with a 1,536-entry (12 KiB) Huffman arena and 32 KiB
  back-reference window. Supports synchronous RAM, on-demand CD ring (`InflateCdStream()`), and
  `$sp`-pivoted coroutine modes (`inflate_stream_start()` / `inflate_stream_step()`).
- **`gtzip` headerless LZSS (`src/RESIDENT/cd/lzss_decompress.c`):** LSB-first 8-bit flag bytes
  where bit `0` emits a literal byte and bit `1` introduces an LZ77 back-reference (length 3..258;
  2-byte short distance 1..128 or 3-byte long distance 1..32,768), using unaligned 4-byte
  `lwr`/`lwl` + `swr`/`swl` copy loops when `distance >= 4`. Unpacks `OVL5_MOVIE` planar MDEC DC
  streams and compressed Arcade lists.

## Custom `"IS"` MDEC video streams (`OVL5_MOVIE`)

`OVL5_MOVIE` (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `movie_loop.c`, `movie_ring.c`) streams
interleaved CD-XA audio (`mode = 0xC0`, `file = 1`, `channel = 7`) and custom video sectors from
`STREAM.DAT` (track 24: 320 px 24-bit opening movie; track 25: 640 px 24-bit Ending 1; track 26:
640 px 24-bit Ending 0 on NTSC only). Each 2,048-byte sector payload contains:

| Sector offset | Size | Field | Semantics |
| --- | ---: | --- | --- |
| `0x00` | 2 B | `magic` | `0x0160` PlayStation stream frame marker |
| `0x02` | 2 B | `type` | ASCII `"IS"` (`0x5349`) custom frame type |
| `0x04..0x1F` | 28 B | Header | `chunk` (`+0x04`), `total_chunks` (`+0x06`), `frame` (`+0x08`), `end_frame & 0x3FFFFFFF` (`+0x10`) |
| `0x20..0x7FF` | 2,016 B | Bitstream | 504 words concatenated into a ring slot (9 chunks / 18,144 B standard; 11 chunks / 22,176 B on `europe/arcade`) |

```bytefield
v1
bytes 32 endian=little title="Custom \"IS\" MDEC sector header (movie_ring_read_sector)"
caption "First 8 words (32 B) read by movie_ring_read_sector() ahead of the 2,016 B (504-word) bitstream payload."
field name="magic" offset=0x00 size=2 value="0x0160" fill=solid
field name="type" offset=0x02 size=2 value="0x5349 (IS)" fill=solid
field name="chunk" offset=0x04 size=2 type="u16" fill=light
field name="total_chunks" offset=0x06 size=2 type="u16" fill=light
field name="frame" offset=0x08 size=4 type="u32" fill=white
field name="unread" offset=0x0C size=4 type="u32" fill=hatch
field name="end_frame" offset=0x10 size=4 type="u32 (& 0x3FFFFFFF)" fill=light
field name="reserved" offset=0x14 size=12 type="u32[3]" fill=hatch
```

Each assembled frame begins with a 10-byte header (`in_hdr[0..4]` in `mdec_decode_bitstream()`),
followed by planar `gtzip`-compressed high/low DC bytes and a custom AC VLC bitstream decoded via
GTE `LZCS`/`LZCR` against `g_mdec_vlc_table[11][64]`:

```bytefield
v1
bytes 10 endian=little title="Assembled \"IS\" MDEC frame header (mdec_decode_bitstream)"
caption "Five u16 words precede the planar gtzip DC block (length = dc_bytes) and AC VLC stream."
field name="rl_words/2" offset=0x00 size=2 type="u16 -> out[0]" fill=light
field name="mdec_hdr" offset=0x02 size=2 type="u16 -> out[1]" fill=light
field name="width" offset=0x04 size=2 type="u16 px" fill=white
field name="height" offset=0x06 size=2 type="u16 px" fill=white
field name="dc_bytes" offset=0x08 size=2 type="u16 gtzip len" fill=solid
```

## Audio banks and sequences (`INST`, `SEQG`, `ENGN`)

The resident 24-voice SPU engine (`src/RESIDENT/audio/sound_driver.c`, `seq_control.c`,
`seq_fade.c`, `sound_tables.c`) consumes three binary formats:

- **`INST`:** ADPCM sample wavebank and instrument descriptor table uploaded to SPU RAM starting at
  `0x1010` via DMA channel 4 (`spu_dma_transfer.c`).
- **`SEQG`:** 16-track MIDI-style sequence container with 7-bit VLQ delta times, note-on
  (`0x80..0xFF`), 14-bit pitch bend (`0x40..0x7F`), 4-level loops (`0x20..0x3F`, opcodes 1–2),
  program/volume/pan/tempo events (opcodes 3–6), and per-channel fades.
- **`ENGN`:** Dual-channel (on-throttle and off-throttle) RPM-banded ADPCM loop tables crossfaded
  continuously with quarter-wave sine curves (`gt_sin_tbl`) in `engine_sound_update()`.

## Memory card save formats (`*GAME` and `*REPLAY`)

Implemented in `src/RESIDENT/save/resident_replay_dir_and_media.c`, `src/RESIDENT/save/save_records_and_garage.c`,
and `src/RESIDENT/runtime/checksum.c`:

- **Unified Career and Arcade save (`BASCUS-94455GAME` / `BISCPS-10116GAME` / `BESCES-02380GAME`):**
  Uncompressed 32,416-byte layout (`0x7EA0` B, 4 blocks, returned by `GetGameSaveByteSize()`):
  512 B PS1 `"SC"` header + 3-frame 16×16 4bpp icon (`0x0000..0x01FF`), 31,900 B raw snapshot of
  `g_race_block_base` (`0x0200..0x7E9B`, holding options, Game Day, 248 event nibbles, 128 course
  times, 6×10×164 B license records, three 164 B Machine Test tables, and the 16,424 B 100-car Home
  Garage), and a trailing IEEE 802.3 CRC-32 (`compute_data_checksum()`, `0x7E9C..0x7E9F`):

```bytefield
v1
bytes 32416 endian=little title="*GAME unified save block layout (struct GameSaveBlock)"
caption "Packed by card_pack_game_save(); CRC-32 covers bytes 0x0000..0x7E9B (32,412 B)."
field name="PS1 SC header + 3-frame icon" offset=0x0000 size=512 type="u8[512]" fill=light
field name="g_race_block_base snapshot" offset=0x0200 size=31900 type="u8[31900]" fill=white
field name="CRC-32" offset=0x7E9C size=4 type="u32" fill=solid
```

- **Replay container (`*REPLAY`, 2..15 blocks):** 512 B `"SC"` header with EUC-JP -> Shift-JIS
  title (`g_replay_card_title_eucjp`), 4 B metadata (`count`, pad, `max_blocks`), 1,922 B mini-FAT
  chain (`short table[961]`) plus 2 B alignment padding (`0x0986..0x0987`), 2,944 B directory
  (`entries[32]`, 92 B each with per-entry CRC-32), 4 B directory CRC-32 (`0x1508`), and chained
  128-byte data sectors starting at `0x1580` holding raw `RaceSetup` records plus delta-RLE
  `InputStream` runs:

```bytefield
v1
bytes 5388 endian=little title="*REPLAY directory header layout (struct ReplayDirectory)"
caption "Validated by ValidateReplayDirectory(); 4 B CRC-32 at +0x1508 covers the preceding 5,384 B (data sectors begin at +0x1580)."
field name="SC header + icon" offset=0x0000 size=512 type="u8[512]" fill=light
field name="meta" offset=0x0200 size=4 type="count/max" fill=white
field name="FAT table[961]" offset=0x0204 size=1922 type="i16[961]" fill=white
field name="entries[32]" offset=0x0988 size=2944 type="92 B x 32" fill=light
field name="dir CRC-32" offset=0x1508 size=4 type="u32" fill=solid
```
- **Gran Turismo 1 import (`*GT`, 5 blocks, 27,556 B):** Validated with GT1's hybrid rolling-sum +
  CRC-16-CCITT (`0x11021`) checksum (`title_save_compute_checksum()`) to grant GT2 B and A
  licenses.
