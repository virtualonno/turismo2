# Saves, Memory Card driver, and regional formats

Gran Turismo 2 uses a single cross-disc save and replay architecture within each region, backed by
an interrupt-driven resident Memory Card driver with mandatory read-back verification, bad-sector
remapping, incremental formatting, IEEE 802.3 CRC-32 protection, and Gran Turismo 1 license import.

## Resident Memory Card driver

`card_manager_init` (`src/RESIDENT/render/draw_entry.c`, via `PSX_ENTRY_card_manager_init`) opens
nine `EvMdINTR` Sony Runtime Library events (`HwCARD` / `SwCARD`, routed through the 9-entry handler table
`card_event_flag_handlers()` in `src/RESIDENT/card/card_events.s`) into `g_card_manager_state` and
registers `card_manager_vsync_update` (`src/RESIDENT/card/card_vsync.c`) at VSync priority
`0xFFFE0000`, alternating polls between Port 1 (`chan = 0`) and Port 2 (`chan = 16`). Active
asynchronous transfers execute inside `g_card_op_state` (`src/RESIDENT/card/card_op_busy.c`).

```mermaid
flowchart TD
    VSYNC["card_manager_vsync_update (prio 0xFFFE0000): alternate Port 1 (0) / Port 2 (16)"] --> SCAN["States 0..5: detect card, read header & directory (GT2_ABORT_SCAN_ON_CARD_SWAP aborts on EvSpNEW)"]
    SCAN --> OP["Async sector op in g_card_op_state (card_op_busy.c)"]
    OP -->|"Write"| WSEC["cardHandleSectorTransferResult: write 128 B (up to 10 retries) -> mandatory read-back crt_memcmp(..., 128)"]
    WSEC -->|"Mismatch / fail"| BAD["card_register_bad_sector: record in slots 16..35, remap to replacement sector 36+"]
    WSEC -->|"Verified"| NEXT["Advance to next 128 B sector"]
    OP -->|"Format"| FMT["card_begin_format -> card_format_slot_step: incremental sector formatting per VSync"]
```

- **Verify-after-write and bad-sector remapping (`src/RESIDENT/card/card_sector_transfer.c`,
  `src/RESIDENT/runtime/runtime_hooks_tail.c`):** Every 128-byte sector write in
  `cardHandleSectorTransferResult` retries up to 10 times and immediately reads the sector back for
  a full 128-byte `crt_memcmp()`. On mismatch or write error, `card_register_bad_sector()` logs the
  failing sector in PlayStation bad-sector directory entries 16..35 and redirects reads/writes to
  replacement sectors 36+ (`card_resolve_sector()`).
- **Mid-scan card-swap hardening (`GT2_ABORT_SCAN_ON_CARD_SWAP`):** On the five discs after
  `japan/arcade`, receiving `EvSpNEW` during directory scan states 3..5 aborts cleanly instead of
  looping `_card_clear()` on a newly swapped card.
- **Incremental card formatting (`src/RESIDENT/card/glyph_and_card_format.c`):** For unformatted
  cards, `card_begin_format()` installs `card_format_slot_step`, writing directory and free-list
  sectors incrementally inside the resident VSync state machine without freezing menu animation.

## Regional filenames and unified cross-disc sharing

Both discs in each region share identical save and replay filenames anchored to the region's Arcade
disc product serial (`include/gt2_text_layout.h`, `src/RESIDENT/save/resident_replay_dir_and_media.c`,
`src/OVL1_TITLE/menu/title_menu_data.c`):

| Region (`#if`) | Game save (4 blocks) | Replay container (2..15 blocks) | GT1 license import (5 blocks) |
| --- | --- | --- | --- |
| Japan (`GT2_LOCALE_JP`) | `BISCPS-10116GAME` | `BISCPS-10116REPLAY` | `BISCPS-10045GT` |
| North America (`GT2_LOCALE_US`) | `BASCUS-94455GAME` | `BASCUS-94455REPLAY` | `BASCUS-94194GT` |
| Europe (`GT2_LOCALE_EU`) | `BESCES-02380GAME` | `BESCES-02380REPLAY` | `BESCES-00984GT` |

## Game save format (`*GAME`, 4 blocks / 32,416 bytes)

Serialized by `card_pack_game_save()` and validated by `card_validate_read_block()`
(`src/RESIDENT/save/resident_replay_dir_and_media.c`; transferred as `0x7F00` B = 254 sectors, exact
payload size returned by `GetGameSaveByteSize()`):

| File offset | Size | Contents |
| --- | ---: | --- |
| `0x0000..0x01FF` | 512 B | PS1 `"SC"` header, 3-frame animated 16×16 4bpp icon (`flag = 0x13`), Shift-JIS title (`ＧＴ２　Ｇａｍｅ　Ｆｉｌｅ`, converted at runtime via `jis_to_shift_jis()`) |
| `0x0200..0x7E9B` | 31,900 B | Uncompressed raw snapshot of `g_race_block_base` (`0x7C9C` B): locale ID (`+0x0200`), options, Game Day, 248 event completion nibbles (`+0x0318`), 128 course best times (`+0x0418`), 6×10×164 B license tables (`+0x1618`, including hidden Kids Prize grade 1 and attempt counter), three 164 B Machine Test tables (`+0x3C88`, `+0x3D2C`, `+0x3DD0`), and the 16,424 B 100-car Home Garage (`slots[0]` at `+0x3E74`) |
| `0x7E9C..0x7E9F` | 4 B | IEEE 802.3 reflected CRC-32 (`compute_data_checksum()`) over bytes `0x0000..0x7E9B` |

The RAM-only Guest Garage (`slots[1]` at `g_race_block_base + 31900`, 16,424 B) sits immediately
past the persisted 31,900-byte slice and is never written back into `*GAME`. On late-December
discs (`GT2_BOUNDED_RANKING_SLOTS`), loading or inserting into a Machine Test ranking list
repairs saves corrupted by early NTSC Arcade discs via
`if ((unsigned char)list->count > 8) list->count = 0;`.

## Replay and ghost container (`*REPLAY`, 2..15 blocks)

Implemented in `src/RESIDENT/save/resident_replay_dir_and_media.c` (`ValidateReplayDirectory()`,
`ReadReplayDirectoryEntryData()`, `UpdateReplayDirectoryChecksum()`, `WriteReplayDirectoryEntry()`)
as a 128-byte-sector mini-FAT filesystem storing up to 32 entries (up to 917 data sectors at 15
blocks):

| File offset | Size | Contents |
| --- | ---: | --- |
| `0x0000..0x01FF` | 512 B | PS1 `"SC"` header, animated icon, Shift-JIS title converted from `g_replay_card_title_eucjp` (`ＧＴ２　Ｒｅｐｌａｙ　Ｆｉｌｅ`) |
| `0x0200..0x0987` | 1,928 B | Entry count, `max_blocks = (blocks << 6) - 43`, and `short table[961]` FAT chain (`960` free, `-1` EOF) |
| `0x0988..0x1507` | 2,944 B | `entries[32]` (92 B each: 32 B user title defaulting to `"No Name"`, 32 B display text, mode, entry type `0` full replay or `1` single-car ghost/best-lap, course hash, start sector, sector count, exact byte size, and per-entry payload CRC-32) |
| `0x1508..0x150B` | 4 B | Directory CRC-32 over bytes `0x0000..0x1507` (5,384 B) |
| `0x1580..end` | Variable | Chained 128-byte data sectors storing 4-byte-aligned raw copies of `RaceSetup`, car settings, lap logs, and delta-RLE `InputStream` payloads (`pack_race_replay()` for type 0, `pack_single_car_replay()` for type 1) |

Neither `*GAME` nor `*REPLAY` files apply gzip or LZSS compression; replay compaction comes solely
from `InputStream` delta-RLE varint encoding. While `ValidateReplayDirectory()` accepts 2..15
blocks, both creation UIs (`src/RESIDENT/menu/menu_handlers.c`, `src/OVL1_TITLE/selection/title_state.c`)
enforce a minimum of 3 blocks.

## Checksum algorithms, Trade/Merge, and GT1 license import

- **IEEE 802.3 CRC-32 (`compute_data_checksum()` in `src/RESIDENT/runtime/checksum.c`):** Reflected
  polynomial `0xEDB88320` (init `~0U`, final `~crc`), invoked across all seven save and replay
  validation/write paths in `src/RESIDENT/save/resident_replay_dir_and_media.c`.
- **GT1 save checksum (`title_save_compute_checksum()` in `src/RESIDENT/card/title_load_card_states.c`):**
  Validates 27,556-byte Gran Turismo 1 saves (`*GT`) using GT1's hybrid checksum (upper 16 bits
  rolling sum initialized to `0xAAAA`; lower 16 bits MSB-first CRC-16-CCITT polynomial `0x11021`
  initialized to `0x3770`). On match, `OVL1_TITLE` inspects GT1's 8-test B (`state[11100..11107]`)
  and A (`state[11108..11115]`) license records and grants passing all 10 tests of GT2's B and A
  licenses.
- **Sector parity (`card_sector_checksum()` in `src/RESIDENT/render/debug_text_and_gpu_utils.c`):**
  Computes the PlayStation hardware 128-byte XOR sector parity byte.
- **Trade and Record Merge (`src/OVL1_TITLE/menu/title_row_menu.c`, `title_menu_data.c`):** Allows
  buying garage cars from a second Memory Card `*GAME` save or merging faster course, license, and
  Machine Test times across two cards without overwriting either player's career progress.

Proof: `src/RESIDENT/card/card_events.s`, `src/RESIDENT/card/card_vsync.c`, `src/RESIDENT/card/card_op_busy.c`, `src/RESIDENT/card/card_sector_transfer.c`, `src/RESIDENT/card/glyph_and_card_format.c`, `src/RESIDENT/card/title_load_card_states.c`, `src/RESIDENT/save/resident_replay_dir_and_media.c`, `src/RESIDENT/save/save_records_and_garage.c`, `src/RESIDENT/runtime/checksum.c`, `src/RESIDENT/runtime/runtime_hooks_tail.c`, `src/RESIDENT/menu/menu_handlers.c`, `src/OVL1_TITLE/menu/title_menu_data.c`.
