---
schema: monograph.findings.v1
slug: completion-accounting-and-prize-draws
title: Completion accounting, prize draws, and career economy
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 50
---

# Completion accounting, prize draws, and career economy

Gran Turismo 2's career progression and economy run on four tightly coupled tables inside
`OVL4_GTMENU`, `OVL0_RACE`, and `RESIDENT`: a 248-entry event registry whose completion denominator
shifts by four events between early NTSC Arcade discs and late-December pressings; a 352-byte
`GTMenuCareerStatBlock` whose race-entry and race-finish counters diverge on quits and whose credit
accumulators omit championship bonuses and carry off by one at `100,000,000`; a 32-bit seeded
generator (`next_seeded_random()`) whose 16-bit rotation maps every output onto a multiple of the
Fermat prime `65537`; and a 600-day rotating dealership schedule layered over a 4-bit regional
exclusion mask. Every figure, offset, and threshold below is anchored directly to matched source
across all six retail discs.

## The 248-event registry and completion denominator

Gran Turismo Mode persists event finishes as 512 packed 4-bit nibbles inside
`GTMenuCareerStatBlock.event_nibbles[256]`, indexed by a lexicographically sorted array of 248
packed event codes (`g_gtmenu_sorted_event_names[248]`, `g_gtmenu_event_code_count = 248` in
`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`). Every event entry in the sorted table
belongs to one of ten structural categories, and zero Arcade Mode or drag-racing codes appear
anywhere in the registry.

| Category | Code prefixes | Table entries | Records completion nibble | Reachable (single-lang) | Reachable (PAL dual-lang) |
| --- | --- | ---: | --- | ---: | ---: |
| Championship series heads | `FREECHAMP0501`, `GT30501`, `GT50501`, `GTW0501` | 4 | Yes (`step_post_race`) | 4 | 4 |
| Championship individual legs | `*0502`–`*0505` (4 series × 4 legs) | 16 | No (only `0501` marked) | 0 | 0 |
| License test headers | `LIA00`, `LIB00`, `LIC00`, `LIS00`, `LJA00`, `LJB00` | 6 | No (`event_index = -1`) | 0 | 0 |
| Machine Tests | `G400`, `G1000`, `GMAX` | 3 | No (`event_index = -1`) | 0 | 0 |
| Gran Turismo Rally | `DO2`, `DO3`, `DO7`, `DOC`, `DON`, `DOT`, `DRC`, `DRN`, `DRT` (×3) | 27 | Yes | 27 | 27 |
| Endurance Events | `EFM0001`..`ETM0001` | 10 | Yes | 10 | 10 |
| GT League Nationals | `GJL`, `GBL`, `GFL`, `GGL`, `GIL`, `GUL` | 16 | Yes | 16 | 16 |
| GT League Euro / Pacific | `PFL0001`–`0003`, `EPL0001`–`0003` | 6 | Yes | 6 | 6 |
| Event Synthesizer singles | `FREERACE01`–`FREERACE03` | 3 | Yes | 3 | 3 |
| Special Events | `4WD`, `80S`, `CBM`, `FFC`, `FRC`, `GCC`, `GTA`, `GTC`, `HTC`, `MRC`, `MSC`, `PSC`, `SLS`, `SND`, `STT`, `TCN`, `TCT`, `WGN`, `WLK`, `WOS` | 66 | Yes | 66 | 66 |
| Manufacturer Events | Regional dealership cups (incl. `FPM`/`FPS`, `BVN`/`BVR`, `GON`/`GOR`) | 91 | Yes (2 unlinked, 2/4 locale-gated) | 87 | 89 |
| **Total** | **All `g_gtmenu_sorted_event_names` entries** | **248** | **223 code slots (219 reachable 1-lang)** | **219** | **221** |

### Reachable completion inventory disproves Arcade, license, and drag contributions

`GTMenuGetCompletionPercentHundredths()` (`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`)
counts every index `i` in `0..247` whose stored nibble equals `1` (first place) via
`get_packed_record_nibble()`, then divides `count * 10000` by
`g_gtmenu_event_code_count - GT2_EVENT_COUNT_EXCLUSIONS` with truncating integer division and no
upper clamp. Twenty-five entries in the 248-slot registry can never receive a first-place nibble:
the 16 secondary championship legs (`*0502`–`*0505`) never write a nibble because
`GranTurismoRaceLoop::step_post_race()` (`src/OVL0_RACE/session/gran_turismo_race_loop.cpp`)
records only the series-head code (`*0501`) upon overall championship completion; the 6 license
headers (`LIA00`–`LJB00`) and 3 Machine Tests (`G400`, `G1000`, `GMAX`) are launched through
`GTMenuBuildLicenseTestSessionConfig()` and `GTMenuBuildGEventSessionConfig()`, both of which set
`event_index = -1` and store results in separate license and ranking tables rather than
`event_nibbles`. Neither Arcade Mode events nor cut drag-racing events exist in
`g_gtmenu_sorted_event_names`, refuting the longstanding belief that Arcade clears, license golds,
or missing drag strips enter the GT Mode percentage.

Four additional slots among the 91 Manufacturer Events are unreachable in any single-language
playthrough. The two Peugeot 206 cups (`FPM0001` and `FPS0001`) exist in the sorted array but are
not wired into any dealership race menu on any disc. The remaining four contested slots are two
Vauxhall cups (`BVN0001`, `BVR0001`) and two Opel cups (`GON0001`, `GOR0001`), which occupy
distinct indices in `g_gtmenu_sorted_event_names` even though the Vauxhall dealership appears only
in UK English (`locale == 2`) while the Opel dealership appears in every other locale. Consequently,
only `248 - 25 - 4 = 219` events are reachable in a single language. On early NTSC Arcade discs
(`japan/arcade`, `usa/arcade`), `GT2_EVENT_COUNT_EXCLUSIONS` equals `25`, yielding a denominator of `223` and capping completion at
`219 * 10000 / 223 = 9820` (`98.20%`, truncating integer division). On the four late-December
pressings (`japan/sim`, `europe/arcade`, `europe/sim`, `usa/sim`), `GT2_EVENT_COUNT_EXCLUSIONS`
increases to `29`, shrinking the denominator to `219` so single-language completion reaches
`100.00%`—while European players who switch the five-language selector between English and a
continental language can clear both Vauxhall and Opel cups, registering `221` wins and displaying
`221 * 10000 / 219 = 10091` (`100.91%`).

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `g_gtmenu_sorted_event_names`, `g_gtmenu_event_code_count`, `GTMenuBuildLicenseTestSessionConfig()`, `GTMenuBuildGEventSessionConfig()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuGetCompletionPercentHundredths()`, `src/RESIDENT/save/save_records_and_garage.c`, `get_packed_record_nibble()`, `src/OVL0_RACE/session/gran_turismo_race_loop.cpp`, `include/gt2_race_config.h`.

## Career stat block layout and accounting defects

The persistent career ledger sits inside `g_race_block_base` at byte offset `+0xB8` as a 352-byte
`GTMenuCareerStatBlock` (`src/OVL4_GTMENU/gtmenu_hooks_internal.h`), preserved verbatim inside the
31,900-byte `*GAME` Memory Card save snapshot.

```bytefield
v1
bytes 352 endian=little title="GTMenuCareerStatBlock layout (g_race_block_base + 0xB8, 352 B)"
caption "Persistent career statistics block inside g_race_block_base; words at +0x48..+0x5F track race entries, wins, average finish, and lifetime split credits."
field name="arcade_course_flags[64]" offset=0x00 size=64 type="u8[64]" value="Easy/Norm/Diff bits" fill=light
field name="total_days" offset=0x40 size=4 type="u32" value="boots at 1" fill=white
field name="career_flags / vs_wins" offset=0x44 size=4 type="u16[2]" value="P1 / P2 VS wins" fill=white
field name="total_races" offset=0x48 size=4 type="u32" value="+1 on race ENTRY" fill=solid
field name="total_wins" offset=0x4C size=4 type="u32" value="+1 on finish == 1" fill=solid
field name="num" offset=0x50 size=4 type="u32" value="sum of finish ranks" fill=light
field name="den" offset=0x54 size=4 type="u32" value="+1 on FINISH only" fill=light
field name="split_credits_hi" offset=0x58 size=4 type="u32" value="100M units (cap 2^31-1)" fill=white
field name="split_credits_lo" offset=0x5C size=4 type="u32" value="0..100,000,000 bug" fill=solid
field name="event_nibbles[256]" offset=0x60 size=256 type="u8[256]" value="512 4-bit best ranks" fill=light
```

### Quitting a race lowers win percentage without affecting average finish

Two separate call sites update the race-count fields in `GTMenuCareerStatBlock`, creating a
structural asymmetry whenever a player retires or exits mid-race. Upon entering a GT Mode single
race or championship leg (`race_type == 1` or `10`), `GranTurismoRaceLoop::step_intro()`
(`src/OVL0_RACE/session/gran_turismo_race_loop.cpp`) immediately increments `total_races` (`+0x48`,
aliased in `OVL4_GTMENU` as `g_gtmenu_total_race_count`). The finish-rank fields—`total_wins`
(`+0x4C`), `num` (`+0x50`), and `den` (`+0x54`)—are updated only when the car crosses the finish
line and `record_race_finish_position()` (`src/RESIDENT/save/save_records_and_garage.c`) executes.

When GT Mode formats the status screen (`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`),
`GTMenuGetWinPercentageHundredths()` clamps `total_wins` at `429496` (to prevent 32-bit unsigned
overflow on `* 10000`) and evaluates `wins * 10000 / races`, whereas
`GTMenuGetRaceStatRatioHundredths()` evaluates `num * 100 / den`. Retiring before the checkered
flag therefore increments the Win % denominator (`total_races`) while leaving both `num` and `den`
untouched, permanently diluting Win % while allowing Average Finish to remain `1.00`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/session/gran_turismo_race_loop.cpp`, `src/RESIDENT/save/save_records_and_garage.c`, `record_race_finish_position()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuGetWinPercentageHundredths()`, `GTMenuGetRaceStatRatioHundredths()`, `src/OVL4_GTMENU/gtmenu_hooks_internal.h`.

### Championship overall prize payouts bypass the lifetime split-credit ledger and carry off by one

Gran Turismo 2 tracks spendable cash separately from lifetime earnings: spendable cash lives in the
garage block and clamps to `99,999,999` via `adjust_clamped_eight_digit_total()`
(`src/RESIDENT/save/save_records_and_garage.c`), while lifetime total prize credits occupy the
base-`10^8` split pair `(split_credits_hi, split_credits_lo)` at `+0x58` and `+0x5C`, updated by
`add_split_credits()`. Two independent defects corrupt the lifetime split-credit ledger.

First, `gt_init_post_race_prize_page()` (`src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`)
awards overall championship prize money (`list->overallPrizeCredits`) by calling
`adjust_clamped_eight_digit_total()` on the garage cash word without calling `add_split_credits()`
on the career stat block. By contrast, individual race prize screens (`gt_init_result_prize_page()`
and `gt_init_alternate_result_prize_page()` in `src/OVL0_RACE/results/race_results_pages.c`) invoke
both helpers. Every championship bonus payout therefore enters spendable cash while remaining
permanently invisible to the career "Total Prize Credits" counter.

Second, both `add_split_credits()` (testing `low_val < 0x5f5e101`, i.e., `100,000,001`) and
`GTMenuSumGarageCarCredits()` (`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, testing
`lo > 100000000`) use a strictly-greater threshold instead of `>= 100,000,000`. When the low word
lands on exactly `100,000,000`, no carry propagates into the high word. The decimal formatters
`gtmenu_format_credits()` and `gtmenu_format_split_credits()` (`src/OVL4_GTMENU/gtmenu_credit_format.c`)
then divide the low word by `10,000,000`, obtaining quotient `10`, and emit `'0' + 10 = ':'`
(ASCII `0x3A`) in the ten-millions position instead of rolling over to `100,000,000`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`, `gt_init_post_race_prize_page()`, `src/OVL0_RACE/results/race_results_pages.c`, `gt_init_result_prize_page()`, `gt_init_alternate_result_prize_page()`, `src/RESIDENT/save/save_records_and_garage.c`, `adjust_clamped_eight_digit_total()`, `add_split_credits()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuSumGarageCarCredits()`, `src/OVL4_GTMENU/gtmenu_credit_format.c`, `gtmenu_format_credits()`, `gtmenu_format_split_credits()`.

## Fermat-prime VSync RNG mirroring and two-stage prize draws

All prize-car paint rolls, post-race prize-car selections, trackside billboard shuffles, and AI
opponent selections route through one 6-instruction generator in `src/RESIDENT/runtime/random.c`:
`next_seeded_random()`, which updates `*state = (*state * 17) + 17` and XORs the resulting 32-bit
word with its 16-bit halfword rotation.

```math
v1
completion_hundredths: floor(frac(wins * 10000, 248 - GT2_EVENT_COUNT_EXCLUSIONS))
lcg_step: n = (seed * 17 + 17) % 2^32
halfword_fold: h = xor((n >> 16) & 0xFFFF, n & 0xFFFF)
fermat_mirror: rng_out = (h << 16) | h = h * 65537
rollup_normal: step = floor(frac(floor(frac(tally, 3))^2, 50)) + 1
rollup_fast: step_fast = step * 10 + 1
```

### Halfword rotation collapses next_seeded_random() onto multiples of Fermat prime 65537

Let `n = (seed * 17 + 17) mod 2^32` have upper halfword `hi = (n >> 16) & 0xFFFF` and lower
halfword `lo = n & 0xFFFF`. Rotating `n` by 16 bits swaps `hi` and `lo`, so XORing `n` with its
rotation yields identical upper and lower halfwords `h = hi ^ lo` in `0..65535`:

`out = (h << 16) | h = h * 65537`.

Because `65537 = 2^16 + 1` is the fourth Fermat prime, every 32-bit return value of
`next_seeded_random()` belongs to a 65,536-element subgroup of `Z / 2^32 Z` and is divisible by
`65537`. Crucially for prize-car draws, callers seed `state` directly from the hardware VSync
counter `disp_wait_vsync(0)` and reduce `out % count` (with `count` typically `2`, `3`, or `4`).
Since `65537 == 1 (mod 2)`, `65537 == 2 (mod 3)`, and `65537 == 1 (mod 4)`, consecutive VSync
frames step `lo` by `+17` (`17 == 1 mod 4`, `17 == 2 mod 3`, `17 == 1 mod 2`), cycling `out % 4`
forward (`0 -> 1 -> 2 -> 3`) whenever `hi` is even. Every `3855` or `3856` frames (~64.25 seconds at
60 Hz NTSC), `n` carries from `lo` into `hi`, flipping bit 0 of `hi` and inverting bit 0 of
`h = hi ^ lo`. That parity inversion introduces both a carry-slip (skipping one residue and
repeating the previous parity) and a complete reversal of the `mod 4` cycle direction (`3 -> 2 -> 1 -> 0`)
for the entire next odd-`hi` band!

*Constructed worked trace:* stepping `next_seeded_random()` across the first 16-bit carry boundary
at VSync frames `3,852` through `3,858` (assuming a single call per frame from `disp_wait_vsync(0)`):

| VSync `seed` | `n = seed * 17 + 17` | `hi` | `lo` | `h = hi ^ lo` | `out = h * 65537` | `out % 2` | `out % 3` | `out % 4` | Boundary behavior |
| ---: | --- | --- | --- | --- | --- | ---: | ---: | ---: | --- |
| `3,852` | `0x0000FFDD` | `0x0000` | `0xFFDD` | `0xFFDD` (`65,501`) | `0xFFDDFFDD` (`4,292,739,037`) | `1` | `1` | `1` | Forward `mod 4` (`+1`) |
| `3,853` | `0x0000FFEE` | `0x0000` | `0xFFEE` | `0xFFEE` (`65,518`) | `0xFFEEFFEE` (`4,293,853,166`) | `0` | `2` | `2` | Forward `mod 4` (`+1`) |
| `3,854` | `0x0000FFFF` | `0x0000` | `0xFFFF` | `0xFFFF` (`65,535`) | `0xFFFFFFFF` (`4,294,967,295`) | `1` | `0` | `3` | Peak before carry |
| `3,855` | `0x00010010` | `0x0001` | `0x0010` | `0x0011` (`17`) | `0x00110011` (`1,114,129`) | `1` | `1` | `1` | Carry-slip: `mod 4 = 0` skipped, `mod 2 = 1` repeats |
| `3,856` | `0x00010021` | `0x0001` | `0x0021` | `0x0020` (`32`) | `0x00200020` (`2,097,184`) | `0` | `1` | `0` | Odd `hi` flips bit 0: `mod 4` reverses (`1 -> 0`) |
| `3,857` | `0x00010032` | `0x0001` | `0x0032` | `0x0033` (`51`) | `0x00330033` (`3,342,387`) | `1` | `0` | `3` | Reversed `mod 4` (`0 -> 3`) |
| `3,858` | `0x00010043` | `0x0001` | `0x0043` | `0x0042` (`66`) | `0x00420042` (`4,325,442`) | `0` | `0` | `2` | Reversed `mod 4` (`3 -> 2`) |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/runtime/random.c`, `next_seeded_random()`, `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`, `race_vsync_random_below()`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuLoadEventPrizes()`.

### Two-stage VSync prize draws decouple paint from car selection and forfeit license prizes on a full garage

Prize-car generation splits across two overlays separated by the entire race session. Before
launching `OVL0_RACE`, `GTMenuLoadEventPrizes()` (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`)
reads the event's candidate list (up to four prize cars), captures a pre-race VSync seed via
`disp_wait_vsync(0)`, draws a random paint swatch for each candidate using
`values[next_seeded_random(&seed) % count]`, and pre-materializes every candidate's full 164-byte
`GarageEntry` into `g_race_block_base + 0xbccc`. After a first-place race or championship finish,
`gt_init_post_race_prize_page()` (`src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`) or
`gt_init_alternate_result_prize_page()` (`src/OVL0_RACE/results/race_results_pages.c`) selects the
winning candidate index by calling `race_vsync_random_below(list->count)`, which fetches a fresh
`disp_wait_vsync(0)` and reduces `next_seeded_random(&seed) % count`, then attempts to store the
pre-built `GarageEntry` with `append_ranking_table()` (`src/RESIDENT/save/save_records_and_garage.c`).

```mermaid
flowchart LR
%% caption: Two-stage VSync prize-car pipeline contrasting repeatable race draws against one-time all-gold license forfeiture.
    S1["Stage 1 (OVL4_GTMENU): GTMenuLoadEventPrizes() reads disp_wait_vsync(0) and draws paints into g_race_block_base + 0xBCCC"] --> RACE["OVL0_RACE: race or license test runs"]
    RACE -->|"Race win"| S2R["Stage 2 (Race): race_vsync_random_below() picks candidate index"]
    S2R --> APP1["append_ranking_table()"]
    APP1 -->|"Garage < 100"| WIN1["Car added; event remains repeatable"]
    APP1 -->|"Garage == 100"| DROP1["Returns 0; car silently dropped (re-winnable)"]
    RACE -->|"License gold"| LIC1["race_update_license_test_rank() writes rank = 4"]
    LIC1 --> LIC2["race_check_license_all_gold_prize(): previouslyAllGold == 0?"]
    LIC2 --> APP2["append_ranking_table()"]
    APP2 -->|"Garage < 100"| WIN2["All-gold prize car awarded"]
    APP2 -->|"Garage == 100"| FORFEIT["Returns 0; rank stays 4 -> permanently forfeited"]
```

When the player's garage already holds all `100` cars, `append_ranking_table()` returns `0` without
overwriting any slot or prompting the user. For normal races, the prize car is dropped for that run
but can be won again by repeating the event. For all-gold license prizes, however,
`license_test_step_result_transition()` (`src/OVL0_RACE/results/race_license_ui_and_result_transition.c`)
commits the new gold rank (`rank = 4`) via `race_update_license_test_rank()` and then calls
`race_check_license_all_gold_prize()`, which grants the bonus car only on the transition where
`previouslyAllGold == 0`. Because the gold rank remains written to the license table even when
`append_ranking_table()` returns `0`, earning the final gold trophy of any license with a full
100-car garage permanently forfeits that license's prize car on that save file.

During the post-race credit tally screen, `race_update_prize_results_page()`
(`src/OVL0_RACE/results/race_results_pages.c`) rolls the prize money into the player's balance using
a quadratic step counter: `tally` initializes to `3` and increments once per rendered frame up to a
cap of `3,000`, computing `step = (tally / 3) * (tally / 3) / 50 + 1` (rising from `2` Cr/frame at
frame 0 to `20,001` Cr/frame at frame `2,997`). Holding Cross or Circle (`held & 0xa00`) multiplies
each frame's transfer to `step * 10 + 1`, accelerating the roll-up to `200,011` Cr/frame at cap.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuLoadEventPrizes()`, `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`, `gt_init_post_race_prize_page()`, `race_vsync_random_below()`, `src/OVL0_RACE/results/race_results_pages.c`, `gt_init_alternate_result_prize_page()`, `race_update_prize_results_page()`, `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, `license_test_step_result_transition()`, `race_update_license_test_rank()`, `race_check_license_all_gold_prize()`, `src/RESIDENT/save/save_records_and_garage.c`, `append_ranking_table()`.

## Used-car schedule, regional car masks, and dealership economy

Dealership inventories, regional vehicle exclusions, resale values, aftermarket wheel pricing, and
car-wash fees are governed by static packed tables rather than dynamic simulation state.

### Booting total_days at 1 shortens the opening used-car window to nine days inside a 600-day cycle

At new-career initialization, `boot_clear_record_and_set_word16()` (`src/BOOT/boot_game_state_defaults.c`)
zeroes the career block and initializes `total_days` (`g_race_block_base + 0xB8 + 0x40`, aliased in
`OVL4_GTMENU` as `g_gtmenu_car_list_cycle_counter`) to `1`. Every time GT Mode loads dealership
stock, `GTMenuRunAndDispatchSession()` (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`) computes
`section = (g_gtmenu_car_list_cycle_counter / 10) % 60` and passes it to
`gtmenu_load_and_filter_car_lists()` (`src/OVL4_GTMENU/gtmenu_item_list.c`), which also reduces
`section_number % 60` before reading 39 dealership car lists from `GT2.VOL`.

Each list contains static `MenuItem` records (`int id; int data;`), where every used car's model,
paint variant, and purchase price are baked into the disc table with zero mileage-based
depreciation. Because `total_days` starts at `1` instead of `0`, window `0` (`days / 10 == 0`)
lasts only nine game days—Days `1..9`—before switching to window `1` on Day `10`. Windows `1..59`
each span ten full days (`10..19` through `590..599`), and Day `600` wraps back to window `0` for a
full ten-day span (`600..609`), establishing a 600-day periodic cycle after the truncated opening
nine-day window.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/BOOT/boot_game_state_defaults.c`, `boot_clear_record_and_set_word16()`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `GTMenuRunAndDispatchSession()`, `src/OVL4_GTMENU/gtmenu_item_list.c`, `gtmenu_load_and_filter_car_lists()`.

### A 4-bit exclusion mask gates regional cars while resale, wheels, and wash use fixed rules

Every vehicle entry in the packed car-table directory stores a 4-bit regional exclusion mask inside
bits `23..26` of its 32-bit packed table offset word, extracted by `get_car_region_exclusion_mask()`
(`src/RESIDENT/car/resident_car_settings.c`) as `(packed_offset >> 23) & 15`.

```bitfield
v1
word bits=32 endian=little title="Packed car-table offset word with 4-bit regional exclusion mask"
caption "Bits 23..26 of the packed offset word encode per-locale car exclusion flags tested by is_car_available_in_current_region()."
field name="record_offset" bits=0..22 role="23-bit packed byte offset" fill=light
field name="excl_jp" bits=23..23 role="locale 0 (JP)" fill=solid enum={0: available, 1: excluded}
field name="excl_us" bits=24..24 role="locale 1 (US)" fill=solid enum={0: available, 1: excluded}
field name="excl_eu_cont" bits=25..25 role="default (EU Fr/De/Es/It)" fill=solid enum={0: available, 1: excluded}
field name="excl_uk" bits=26..26 role="locale 2 (UK En)" fill=solid enum={0: available, 1: excluded}
field name="high_flags" bits=27..31 role="upper directory flags" fill=white
```

`is_car_available_in_current_region()` (`src/OVL4_GTMENU/gtmenu_item_list.c`) branches on the live
locale identifier: bit `0` (`& 1`) excludes cars in Japan (`locale == 0`), bit `1` (`& 2`) excludes
cars in North America (`locale == 1`), bit `3` (`& 8`) excludes cars in UK English (`locale == 2`,
hiding Opel badges in favor of Vauxhall), and bit `2` (`& 4`) serves the `default` branch for
Continental European languages (French, German, Spanish, Italian—hiding Vauxhall badges in favor of
Opel).

Dealership resale and service pricing obey three fixed constants across all six builds:

1. **25% new-price resale (`GTMenu_SellGarageCar()`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`):**
   Selling any owned car credits exactly `GTMenu_GetCarPurchasePrice(entry->car_id) / 4`—one quarter
   of the car's base Table-30 dealership price—ignoring all installed tuning upgrades, racing
   modifications, and used-car purchase discounts.
2. **Flat 2,000 Cr wheels with an 8-BMW exclusion table:** `gtmenu_set_fixed_price_purchase_record()`
   (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`) prices every aftermarket wheel set at a flat
   `2,000` Cr, while `GTMenu_IsCarOutsideExclusionList()` blocks wheel changes on eight specific
   BMW model codes.
3. **50 Cr Car Wash gated by nonzero dirt:** `GTMenu` case `13` (`src/OVL4_GTMENU/gt_menu.cpp`)
   checks `GTMenu_HasAtLeast50RacePrizes()` (`g_race_prize_tally_total >= 50`) alongside a nonzero
   dirt accumulator on the active garage slot, plays a 64-frame wash spin, deducts `50` Cr, and
   resets `washDirt` to `0`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/car/resident_car_settings.c`, `get_car_region_exclusion_mask()`, `src/OVL4_GTMENU/gtmenu_item_list.c`, `is_car_available_in_current_region()`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `GTMenu_SellGarageCar()`, `GTMenu_GetCarPurchasePrice()`, `gtmenu_set_fixed_price_purchase_record()`, `GTMenu_IsCarOutsideExclusionList()`, `GTMenu_HasAtLeast50RacePrizes()`, `src/OVL4_GTMENU/gt_menu.cpp`.
