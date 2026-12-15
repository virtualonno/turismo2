# Binary Formats and Disc Containers

Gran Turismo 2's six retail discs store executable overlays, game assets, streaming video, audio banks, and memory-card saves in custom compact containers read directly by the resident kernel and overlays. Only the 47 executables are rebuilt here; external disc archives remain on the reader's retail media.

## Disc Layout (`GRANTURISMO2`)

Each MODE2/2352 retail disc carries:
- `SYSTEM.CNF` (`BOOT = cdrom:\SC*_*;1`, `TCB = 4`, `EVENT = 10`, `STACK = 801FFF00`).
- The main PS-X executable (`SCUS_944.55`, `SCUS_944.88`, `SCPS_101.16`, `SCPS_101.17`, `SCES_023.80`, or `SCES_123.80`), packing `BOOT` (`0x80010000..pc0`) followed by `RESIDENT` (`pc0..end`).
- `GT2.OVL` — compressed archive of the six runtime overlays (`OVL0_RACE`..`OVL5_MOVIE`).
- `GT2.VOL` — monolithic hierarchical virtual filesystem holding car models, textures, tracks, localized text tables, replays, menus, and sound banks (`g_volume_base_lba`).
- `STREAM.DAT` / movie streams — interleaved CD-XA audio and custom `"IS"` MDEC video tracks (`g_movie_base_lba`, indexed by `g_movie_sector_offsets`).

## `GT2.OVL` Overlay Container

`GT2.OVL` starts with a 48-byte (`0x30`-byte) little-endian directory (`g_overlay_archive_table` in `src/RESIDENT/overlay_dispatch.c`) of six `(uint32_t offset, uint32_t compressed_size)` pairs:

| Slot | Overlay | Role |
| ---: | --- | --- |
| `0` | `OVL0_RACE` | 3D race engine, physics, AI, HUD, replays, post-race menus |
| `1` | `OVL1_TITLE` | Title screen, attract mode, options, language select, save load |
| `2` | `OVL2_ARCADE` | Arcade Mode 1P/2P/Time Trial menus, records, Goodies |
| `3` | `OVL3_CARPREP` | Arcade-to-race car/color/opponent preparation bridge |
| `4` | `OVL4_GTMENU` | Gran Turismo Mode map, dealerships, garage, tuning, events, licenses |
| `5` | `OVL5_MOVIE` | Full-motion MDEC movie player |

Immediately following the 48-byte header at offset `0x30` sit six standard RFC 1952 `gzip -9` streams (`FLG = 0x00`, `XFL = 2`, `OS = 3` Unix), each zero-padded to a 4-byte boundary. On retail 2 MiB consoles, `overlay_load_by_index()` streams the selected slot directly from CD-ROM through `InflateCdStream()` into `0x80010000`; on 8 MiB development units (`0x80200000+`), `BOOT` caches the entire `GT2.OVL` in extended RAM for instant memory-to-memory inflation.

## `GT2.VOL` Virtual Filesystem

Indexed during `BOOT` (`src/BOOT/boot_volume_directory.c`, `src/BOOT/boot_archive_path.c`) into the temporary 768 KiB work buffer `g_boot_volume_work_entries` and distilled into the resident offset table `g_volume_directory`:
- **Directory tree (`struct BootEntry`):** 32-byte entries (`uint32_t offset`, `uint16_t index`, `uint8_t flags`, `char name[25]`) supporting hierarchical path lookup (`boot_resolve_archive_path`, e.g., `"/crsmap"`, `"/.text/data-race.txd"`, `"/carparam/gtmode_race.dat.gz"`).
- **Resident lookup:** Each file's sector offset is stored packed in `g_volume_directory.offsets[index]` (`sector = g_volume_base_lba + (offset >> 11)`, byte size `(offsets[index + 1] & ~2047U) - offset`).
- **5-character car identifiers (`src/RESIDENT/resident_car_settings.c`):** Car codes pack 5 characters from the 37-character alphabet `"-0123456789abcdefghijklmnopqrstuvwxyz"` at 6 bits per character into a 30-bit integer via `g_car_code_ascii_lookup` (`encode_five_character_code`).

## Compression Formats: `gzip` (RFC 1951/1952) and `gtzip` LZSS

1. **RFC 1952 `gzip` (`src/RESIDENT/inflate_tables.c`, `src/RESIDENT/inflate_stream.c`):** `inflateGzipStream()` implements a full RFC 1951/1952 inflate engine supporting three input/output callback modes: memory-to-memory, CD-streaming (`InflateCdStream`), and incremental stackful-coroutine decompression (`inflate_stream_start` / `inflate_stream_step`). Used for `GT2.OVL`, `.txd.gz`, `.tim.gz`, `.gmr.gz`, and `/carparam/*.dat.gz`.
2. **`gtzip` LZSS (`src/RESIDENT/lzss_decompress.c`, `src/RESIDENT/load_gtzip_tim.c`):** Lightweight ring-buffered LZSS stream used for fast texture and TIM asset unpacking (`gtzip_decompress`).

## Custom `"IS"` MDEC Video Streams (`OVL5_MOVIE`)

`OVL5_MOVIE` (`src/OVL5_MOVIE/psx_movie_loop.cpp`) streams interleaved video/audio tracks (`24` = Opening Movie 24-bit MDEC, `25` = Ending Movie 1 16-bit MDEC, `26` = Ending Movie 0 16-bit MDEC on NTSC) from `STREAM.DAT`:
- Sector chunks carry a `"IS"` header framing video frame packets and XA audio sectors.
- Video packets feed a GTE-assisted bitstream unpacker into the PlayStation's MDEC hardware (`DecDCTin` / `DecDCTout`), double- or triple-buffered in VRAM depending on resolution and PAL/NTSC cadence.

## Audio Banks and Sequences (`INST`, `SEQG`, `ENGN`)

Processed by the resident 24-voice SPU engine (`src/RESIDENT/sound_driver.c`, `src/RESIDENT/seq_control.c`, `src/RESIDENT/seq_fade.c`, `src/RESIDENT/sound_tables.c`):
- **`INST`:** ADPCM sample wavebank and instrument descriptor table uploaded to SPU RAM via DMA channel 4 (`spu_dma_transfer.c`).
- **`SEQG`:** Multi-track music and UI sound-effect sequence container with per-channel priority, pan, pitch, and volume fade envelopes.
- **`ENGN`:** Dual-channel (on-throttle and off-throttle) pitched engine loop tables keyed by car engine ID, blended continuously with RPM, load, turbo whine, and transmission gear whine during races.

## Memory Card Save Formats (`*GAME` and `*REPLAY`)

Implemented in `src/RESIDENT/resident_hooks.c`, `src/RESIDENT/save_records_and_garage.c`, `src/RESIDENT/checksum.c`, and `src/RESIDENT/card_sector_transfer.c`:

- **Unified Career & Arcade Save (`BASCUS-94455GAME` / `BISCPS-10116GAME` / `BESCES-02380GAME`):**
  - Identical layout across all six discs: **`32,416` bytes (`0x7EA0` bytes = 4 memory-card blocks)** returned by `GetGameSaveByteSize()`.
  - Contains locale ID (`+0`), credits (stored in 1-credit / 100-Yen units, capped at `99,999,999`), day counter, `248`-entry packed 4-bit event completion nibble array (`+184`), Arcade course progress/Normal-win counter flags, `6 × 10` 164-byte license test records (`+5144`, including hidden Kids Prize rank `1` and persistent attempt counter at `entry[2]`), three 164-byte Machine Test ranking tables (`+14984`, `+15148`, `+15312`), the 100-car Garage (`+15476`), and a trailing **CRC-32** checksum (`compute_data_checksum`) at byte offset `32,412`.
  - Both Arcade and Simulation/GT Mode discs read and write the exact same `*GAME` filename (anchored to the region's Arcade serial).
- **Replay Archive (`BASCUS-94455REPLAY` / `BISCPS-10116REPLAY` / `BESCES-02380REPLAY`):**
  - Uses a 128-byte mini-FAT header supporting multiple variable-length compressed ghost/replay slots inside a single multi-block PlayStation memory-card file, titled in full-width EUC-JP `"ＧＴ２　Ｒｅｐｌａｙ　Ｆｉｌｅ"` (`g_replay_card_title_eucjp`).
- **Gran Turismo 1 License Import:** `title_menu_data.c` reads GT1 saves (`BASCUS-94194GT`, `BISCPS-10045GT`, `BESCES-00984GT`) and promotes GT1's 8-test B and A licenses to passing all 10 tests of GT2's B and A licenses.
