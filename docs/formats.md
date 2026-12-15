# Binary formats and disc containers

Gran Turismo 2's six retail discs store executable overlays, game assets, streaming video, audio banks, and memory-card saves in custom compact containers read directly by the resident kernel and overlays. Only the 47 executables are rebuilt here; external disc archives remain on the reader's retail media.

## Disc layout (`GRANTURISMO2`)

Each MODE2/2352 retail disc carries:
- `SYSTEM.CNF` (`BOOT = cdrom:\SC*_*;1`, `TCB = 4`, `EVENT = 10`, `STACK = 801FFF00`).
- The main PS-X executable (`SCUS_944.55`, `SCUS_944.88`, `SCPS_101.16`, `SCPS_101.17`, `SCES_023.80`, or `SCES_123.80`), packing `BOOT` (`0x80010000..pc0`) followed by `RESIDENT` (`pc0..end`).
- `GT2.OVL`: compressed archive of the six runtime overlays (`OVL0_RACE`..`OVL5_MOVIE`).
- `GT2.VOL`: hierarchical virtual filesystem holding car models, textures, tracks, localized text tables, replays, menus, and sound banks (`g_volume_base_lba`).
- `STREAM.DAT` and movie streams: interleaved CD-XA audio and custom `"IS"` MDEC video tracks (`g_movie_base_lba`, indexed by `g_movie_sector_offsets`).

## `GT2.OVL` overlay container

`GT2.OVL` starts with a 48-byte (`0x30`-byte) little-endian directory (`g_overlay_archive_table` in `src/RESIDENT/overlay_dispatch.c`) of six `(uint32_t offset, uint32_t compressed_size)` pairs:

| Slot | Overlay | Role |
| ---: | --- | --- |
| 0 | `OVL0_RACE` | 3D race engine, physics, AI, HUD, replays, post-race menus |
| 1 | `OVL1_TITLE` | Title screen, attract mode, options, language select, save load |
| 2 | `OVL2_ARCADE` | Arcade Mode 1P/2P/Time Trial menus, records, Goodies |
| 3 | `OVL3_CARPREP` | Arcade-to-race car/color/opponent preparation bridge |
| 4 | `OVL4_GTMENU` | Gran Turismo Mode map, dealerships, garage, tuning, events, licenses |
| 5 | `OVL5_MOVIE` | Full-motion MDEC movie player |

Immediately following the 48-byte header at offset `0x30` sit six standard RFC 1952 `gzip -9` streams (`FLG = 0x00`, `XFL = 2`, `OS = 3` Unix), each zero-padded to a 4-byte boundary. On retail 2 MiB consoles, `overlay_load_by_index()` streams the selected slot directly from CD-ROM through `InflateCdStream()` into `0x80010000`; on 8 MiB development units (`0x80200000+`), `BOOT` caches the entire `GT2.OVL` in extended RAM for memory-to-memory inflation.

## `GT2.VOL` virtual filesystem

During startup, `BOOT` (`src/BOOT/boot_volume_directory.c`, `src/BOOT/boot_archive_path.c`) indexes `GT2.VOL` into the temporary 768 KiB work buffer `g_boot_volume_work_entries` and builds the resident offset table `g_volume_directory`. Directory entries (`struct BootEntry`, 32 bytes: `uint32_t offset`, `uint16_t index`, `uint8_t flags`, `char name[25]`) support hierarchical path lookup (`boot_resolve_archive_path`, for example `"/crsmap"`, `"/.text/data-race.txd"`, `"/carparam/gtmode_race.dat.gz"`). At runtime, each file's sector offset is packed in `g_volume_directory.offsets[index]`, giving sector `g_volume_base_lba + (offset >> 11)` and byte size `(offsets[index + 1] & ~2047U) - offset`.

Car codes (`src/RESIDENT/resident_car_settings.c`) pack 5 characters from the 37-character alphabet `"-0123456789abcdefghijklmnopqrstuvwxyz"` at 6 bits per character into a 30-bit integer via `g_car_code_ascii_lookup` (`encode_five_character_code`).

## Compression formats: `gzip` (RFC 1951/1952) and `gtzip` LZSS

- RFC 1952 `gzip` (`src/RESIDENT/inflate_tables.c`, `src/RESIDENT/inflate_stream.c`): `inflateGzipStream()` implements an RFC 1951/1952 inflate engine supporting memory-to-memory inflation, CD streaming (`InflateCdStream`), and incremental stackful-coroutine decompression (`inflate_stream_start` / `inflate_stream_step`). Used for `GT2.OVL`, `.txd.gz`, `.tim.gz`, `.gmr.gz`, and `/carparam/*.dat.gz`.
- `gtzip` LZSS (`src/RESIDENT/lzss_decompress.c`, `src/RESIDENT/load_gtzip_tim.c`): ring-buffered LZSS stream used for texture and TIM asset unpacking (`gtzip_decompress`).

## Custom `"IS"` MDEC video streams (`OVL5_MOVIE`)

`OVL5_MOVIE` (`src/OVL5_MOVIE/psx_movie_loop.cpp`) streams interleaved video and audio tracks from `STREAM.DAT` (track 24 is the 24-bit MDEC opening movie, track 25 is the 16-bit MDEC Ending Movie 1, and track 26 is Ending Movie 0 on NTSC). Sector chunks carry an `"IS"` header framing video packets and XA audio sectors. Video packets feed a GTE-assisted bitstream unpacker into the PlayStation's MDEC hardware (`DecDCTin` / `DecDCTout`), double- or triple-buffered in VRAM depending on resolution and PAL/NTSC cadence.

## Audio banks and sequences (`INST`, `SEQG`, `ENGN`)

The resident 24-voice SPU engine (`src/RESIDENT/sound_driver.c`, `src/RESIDENT/seq_control.c`, `src/RESIDENT/seq_fade.c`, `src/RESIDENT/sound_tables.c`) consumes three bank formats:

- `INST`: ADPCM sample wavebank and instrument descriptor table uploaded to SPU RAM via DMA channel 4 (`spu_dma_transfer.c`).
- `SEQG`: multi-track music and UI sound-effect sequence container with per-channel priority, pan, pitch, and volume fade envelopes.
- `ENGN`: dual-channel (on-throttle and off-throttle) pitched engine loop tables keyed by car engine ID, blended continuously with RPM, load, turbo whine, and transmission gear whine during races.

## Memory card save formats (`*GAME` and `*REPLAY`)

Implemented in `src/RESIDENT/resident_hooks.c`, `src/RESIDENT/save_records_and_garage.c`, `src/RESIDENT/checksum.c`, and `src/RESIDENT/card_sector_transfer.c`:

- Unified Career and Arcade save (`BASCUS-94455GAME` / `BISCPS-10116GAME` / `BESCES-02380GAME`): identical 32,416-byte layout (`0x7EA0` bytes, 4 memory-card blocks, returned by `GetGameSaveByteSize()`) across all six discs. Holds locale ID (`+0`), credits (1-credit / 100-Yen units, capped at 99,999,999), day counter, the 248-entry packed 4-bit event completion nibble array (`+184`), Arcade course progress and Normal-win counter flags, 6 × 10 license test records of 164 bytes each (`+5144`, including hidden Kids Prize rank 1 and attempt counter at `entry[2]`), three 164-byte Machine Test ranking tables (`+14984`, `+15148`, `+15312`), the 100-car Garage (`+15476`), and a trailing CRC-32 (`compute_data_checksum`) at byte offset 32,412. Both Arcade and Simulation/GT Mode discs read and write the same `*GAME` filename anchored to the region's Arcade serial.
- Replay archive (`BASCUS-94455REPLAY` / `BISCPS-10116REPLAY` / `BESCES-02380REPLAY`): uses a 128-byte mini-FAT header holding multiple variable-length compressed ghost/replay slots inside one multi-block PlayStation memory-card file, titled in full-width EUC-JP `"ＧＴ２　Ｒｅｐｌａｙ　Ｆｉｌｅ"` (`g_replay_card_title_eucjp`).
- Gran Turismo 1 license import: `title_menu_data.c` reads GT1 saves (`BASCUS-94194GT`, `BISCPS-10045GT`, `BESCES-00984GT`) and promotes GT1's 8-test B and A licenses to passing all 10 tests of GT2's B and A licenses.
