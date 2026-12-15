# Saves, Memory Card Driver and Regional Formats (`RESIDENT` & `OVL1_TITLE`)

Gran Turismo 2 uses a single cross-disc save and replay architecture within each region, backed by an interrupt-driven resident Memory Card driver with mandatory read-back verification and bad-sector remapping.

## Resident Memory Card Driver (`src/RESIDENT/`)

- **Initialization and VSync polling:** `card_manager_init()` (`src/RESIDENT/draw_entry.c`) opens nine `EvMdINTR` PsyQ events (`HwCARD`/`SwCARD`, assembly stubs in `src/RESIDENT/card_events.s`) into `g_card_manager_state` and registers `card_manager_vsync_update()` (`src/RESIDENT/card_vsync.c`) at priority `0xFFFE0000`, alternating polls between Port 1 (`chan = 0`) and Port 2 (`chan = 16`). Active asynchronous transfers are tracked in `g_card_op_state` (`src/RESIDENT/card_op_busy.c`).
- **Verify-after-write & bad-sector remapping:** every 128-byte sector write in `cardHandleSectorTransferResult()` (`src/RESIDENT/card_sector_transfer.c`) retries up to 10 times and executes a mandatory read-back `crt_memcmp(..., 128)`. On mismatch or write failure, `card_register_bad_sector()` (`src/RESIDENT/runtime_hooks_tail.c`) records the failing sector in PlayStation bad-sector directory slots `16..35` and remaps it to replacement sectors `36+`.
- **Format helper:** `card_begin_format()` installs the `card_format_slot_step` handler (`card_format_step()` in `src/RESIDENT/glyph_and_card_format.c`), formatting unformatted cards incrementally via the resident VSync state machine.

## Regional Filenames and Unified Cross-Disc Sharing

Both discs in each region share identical save and replay filenames, always keyed to the **Arcade disc's** product serial (`src/RESIDENT/resident_hooks.c`, `src/OVL1_TITLE/title_menu_data.c`):

| Region (`#if`) | Game Save (`4` blocks) | Replay Container (`2..15` blocks) | GT1 License Import (`5` blocks) |
| --- | --- | --- | --- |
| Japan (`GT2_LOCALE_JP`) | `BISCPS-10116GAME` | `BISCPS-10116REPLAY` | `BISCPS-10045GT` |
| North America (`GT2_LOCALE_US`) | `BASCUS-94455GAME` | `BASCUS-94455REPLAY` | `BASCUS-94194GT` |
| Europe (`GT2_LOCALE_EU`) | `BESCES-02380GAME` | `BESCES-02380REPLAY` | `BESCES-00984GT` |

## Game Save Format (`*GAME`, `4` Blocks / `32,416` Bytes)

Serialized by `card_pack_game_save()` and verified by `card_validate_read_block()` (`src/RESIDENT/resident_hooks.c`; transferred as `0x7F00` B = `254` sectors):

| File Offset | Size | Contents |
| --- | ---: | --- |
| `0x0000..0x01FF` | `512` B | PS1 `"SC"` header, 3-frame animated 16×16 4bpp icon (`flag = 0x13`), Shift-JIS title (`ＧＴ２　Ｇａｍｅ　Ｆｉｌｅ`, converted at runtime via `jis_to_shift_jis()`) |
| `0x0200..0x7E9B` | `31,900` B | Uncompressed raw copy of `g_race_block_base` (`0x7C9C` B): options, Game Day, 248 event nibbles (`+0x0318`), 128 course best times (`+0x0418`), 6×10×164 B license tables (`+0x1618`), 3 Machine Test lists (`+0x3C88/+0x3D2C/+0x3DD0`), and the `16,424`-byte Home Garage (`slots[0]` at `+0x3E74`) |
| `0x7E9C..0x7E9F` | `4` B | IEEE 802.3 reflected CRC-32 (`compute_data_checksum()`) over bytes `0x0000..0x7E9B` |

## Replay and Ghost Container (`*REPLAY`, `2..15` Blocks)

Implemented in `src/RESIDENT/resident_hooks.c` (`ValidateReplayDirectory`, `ReadReplayDirectoryEntryData`, `UpdateReplayDirectoryChecksum`, `WriteReplayDirectoryEntry`) as a self-contained **128-byte-sector mini-FAT filesystem** storing up to **32 entries** (up to `917` data sectors at 15 blocks):

| File Offset | Size | Contents |
| --- | ---: | --- |
| `0x0000..0x01FF` | `512` B | PS1 `"SC"` header, animated icon, Shift-JIS title converted from `g_replay_card_title_eucjp` (`ＧＴ２　Ｒｅｐｌａｙ　Ｆｉｌｅ`) |
| `0x0200..0x0987` | `1,928` B | Entry count, `max_blocks = (blocks << 6) - 43`, and `short table[961]` FAT chain (`960` = free, `-1` = EOF) |
| `0x0988..0x1507` | `2,944` B | `entries[32]` (`92` B each: 32-B user title defaulting to `"No Name"`, 32-B display text, mode, entry type `0` = full replay / `1` = single-car ghost/best-lap, course hash, start sector, sector count, exact byte size, and **per-entry payload CRC-32**) |
| `0x1508..0x150B` | `4` B | **Directory CRC-32** over bytes `0x0000..0x1507` (`5,384` B) |
| `0x1580..end` | Variable | Chained 128-byte data sectors storing 4-byte-aligned raw copies of `RaceSetup`, car settings, lap logs, and delta-RLE `InputStream` payloads (`pack_race_replay()` for type `0`, `pack_single_car_replay()` for type `1`) |

Neither `*GAME` nor `*REPLAY` files apply gzip or LZSS compression; replay compaction comes purely from `InputStream` delta-RLE encoding. While `ValidateReplayDirectory()` accepts `2..15` blocks, both creation UIs (`menu_handlers.c`, `title_state.c`) enforce a minimum of `3` blocks.

## Checksum Algorithms and GT1 License Import

- **IEEE 802.3 CRC-32 (`compute_data_checksum()` in `src/RESIDENT/checksum.c`):** standard reflected polynomial `0xEDB88320` (init `~0U`, final `~crc`). All seven call sites live in `src/RESIDENT/resident_hooks.c` (game save pack/validate, replay directory validate/update/write, and replay entry read/write).
- **GT1 Save Checksum (`title_save_compute_checksum()` in `src/RESIDENT/title_load_card_states.c`):** validates `27,556`-byte Gran Turismo 1 saves (`*GT`) using GT1's hybrid checksum (upper 16 bits rolling sum initialized to `0xAAAA`; lower 16 bits MSB-first CRC-16-CCITT polynomial `0x11021` initialized to `0x3770`). On success, `OVL1_TITLE` inspects GT1 license tables (`state[11100..11107]` for B, `state[11108..11115]` for A) and grants matching GT2 B and A licenses.
- **Sector XOR checksum (`card_sector_checksum()` in `src/RESIDENT/debug_text_and_gpu_utils.c`):** computes the 128-byte PlayStation Memory Card hardware sector parity byte.

## Regional Display Units and Currency (`include/gt2_units.h`)

All internal simulation and save values use metric SI units (`PS`, `kg`, `kgf·m`, `km/h`, raw `Cr`). Display formatting is controlled by orthogonal capability macros in `include/gt2_config.h`, `include/gt2_units.h`, and `include/gt2_timing.h`:

| Build Family | Power | Weight | Torque | Credits | Video / Timing |
| --- | --- | --- | --- | --- | --- |
| **Japan** (`GT2_LOCALE_JP`) | `ps` (PS) | `kg` | `kgfm` (kgm) | Appends `"00"` (`100` Yen scale) | `60` Hz NTSC |
| **North America** (`GT2_LOCALE_US`) | `ps * 1000 / 1014` (HP) | `kg * 22046 / 10000` (lbs) | `kgfm * 72329 / 10000` (lb-ft) | `1:1` (Cr) | `60` Hz NTSC |
| **Europe** (`GT2_LOCALE_EU`) | `ps * 1000 / 1014` (HP) | `kg` | `kgfm` (kgm) | `1:1` (Cr) | `50` Hz PAL (`504`/`480` interlaced heights, 5-language picker) |
