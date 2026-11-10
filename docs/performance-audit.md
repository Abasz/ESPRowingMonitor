# Performance Audit: Series & Rower Hot Path

**Target:** ESP32-S3 (WEMOS LOLIN S3 Mini), environment `genericAir-lolinS3-mini`, 240 MHz, `-O2`, GCC 14.2, Arduino-ESP32 3.3.12
**Hot path:** `StrokeService::processData()`, called once per flywheel impulse
**Rounds:**

- 2026-04-10: `micros()` audit
- 2026-11-09/10: cycle-accurate hardware benchmark, which supersedes the first round's allocation verdict

## Summary

The adopted changes cut the per-impulse cost by 12–19 % at the production setting N = 6–10. That is 116–147 µs off the mean and 110–159 µs off the worst case, for 0.5–2.5 KB of internal RAM:

- the slope median is computed once per fit, not twice;
- the quadratic residue is kept between pushes;
- one shared median helper works on reusable buffers;
- bounded series reset without freeing;
- the OTA buffer is written in one call.

Other changes were measured and rejected. Not all of them lost time; some won too little to justify their complexity or memory cost:

- `deque` storage;
- ring and sliding-window storage;
- `shrink_to_fit` resets;
- an out-parameter `getData()`;
- alternative median prefix forms.

The 2026-04 conclusion that allocations are too cheap to matter was wrong. It was an artefact of the 1 µs timer.

The same final code was also measured in float and double at `-O2`, `-O3` and `-Os`. `-O2` is the best level, and float takes 26–46 % of the double time at N = 6–18 (see Precision and optimisation level).

**What decides safety is the worst case, not the mean.** `FlywheelService` hands impulses to the loop through a single slot. If one loop iteration (`processData` + `getData` + `processFilterBuffer`) takes longer than the gap to the next impulse, that impulse's delta never reaches the fits. The totals stay correct, but one data point is lost. Real gaps go down to about 2.3 ms (6 impulses per revolution, `limitation.md`). At N = 9 the worst iteration is now about 1.42 ms (it was 1.58 ms).

## Baseline and result

`process` (`processData()` only), mean and worst case in µs:

- **Audit:** the 2026-04 `micros()` figures.
- **7.2.0:** the release tag on the new harness, on its own core 3.3.11.
- **Before:** `master` before these changes (V0).
- **After:** with the changes (V9).

The 2026-11 columns are cycle-counter means over 3 × 1 764 impulses. Each worst case is the median of six repetition maxima.

| N | Audit avg / max | 7.2.0 mean / max | Before mean / max | After mean / max | Change, mean / max |
| --- | --- | --- | --- | --- | --- |
| 3 | 377 / 829 | 372 / 811 | 341 / 771 | 242 / 655 | −29 % / −15 % |
| 4 | 452 / 904 | 466 / 888 | 419 / 853 | 317 / 729 | −25 % / −15 % |
| 5 | 532 / 986 | 547 / 971 | 502 / 932 | 396 / 805 | −21 % / −14 % |
| 6 | 629 / 1 080 | 646 / 1 047 | 602 / 1 031 | 488 / 921 | −19 % / −11 % |
| 7 | 744 / 1 197 | 761 / 1 200 | 715 / 1 151 | 595 / 1 016 | −17 % / −12 % |
| 8 | 890 / 1 322 | 909 / 1 337 | 860 / 1 297 | 730 / 1 156 | −15 % / −11 % |
| 9 | 1 053 / 1 520 | 1 075 / 1 486 | 1 023 / 1 452 | 886 / 1 313 | −13 % / −10 % |
| 10 | 1 203 / 1 661 | 1 226 / 1 632 | 1 177 / 1 581 | 1 034 / 1 422 | −12 % / −10 % |
| 12 | 1 666 / 2 108 | 1 694 / 2 109 | 1 639 / 2 052 | 1 467 / 1 839 | −11 % / −10 % |
| 15 | 2 376 / 2 936 | 2 407 / 2 901 | 2 355 / 2 840 | 2 156 / 2 629 | −9 % / −7 % |
| 18 | 3 443 / 4 190 | 3 472 / 4 181 | 3 418 / 4 123 | 3 173 / 3 861 | −7 % / −6 % |
| 21 | 4 891 / 5 862 | 4 927 / 5 858 | 4 864 / 5 785 | 4 549 / 5 441 | −6 % / −6 % |

7.2.0 on the new harness lands within 1–3 % of the audit's figures. So the cycle counter and the toolchain change almost nothing. The 4–8 % between 7.2.0 and "before" comes from source changes outside the timed code (see Findings, point 3).

---

## Round 1 (2026-04-10): `micros()` audit

**Method:** a `rapid-benchmark` stash replayed a recorded session and timed `processData()` with `micros()` (1 µs resolution), 5 291 samples per N = 3–21.

### Attempt 1: flatten `vector<vector>` into a stride-based 1D buffer

- **What:** the slopes in `TSLinearSeries` and `seriesA` in `TSQuadraticSeries` were moved into flat buffers to improve cache locality.
- **Result:** −21 % at N = 3, +6 % at N = 10, **+53 % at N = 21**. **Rejected.**
- **Cause:** dropping the oldest row from a `vector<vector>` moves (N − 1) row objects of 12 B each. In a flat buffer it moves every value with its row padding: 1 568 B instead of 168 B at N = 15, and 10 192 B for `seriesA`. The memmove cost outweighs any locality gain.

### Attempt 2: median scratch buffers + cached quadratic residue

- **What:** `mutable` median scratch buffers, plus the `TSQuadraticSeries` residue kept as a member instead of being built on every push.
- **Result:** no change within ±2 %. It was rejected as "below timer resolution". **Round 2 overturned this verdict:** both halves are clear gains (V1a, V1b below). A mean over 5 291 samples resolves far below 1 µs, so the resolution argument cannot hold. Why the audit measured 0 % is unknown.

---

## Round 2 (2026-11): cycle-accurate hardware benchmark

### Method

- **Harness:**
  - It replays the `genericAir` recording (1 764 impulses) without real-time pacing, with N stepped from 3 to 21 through NVS and a restart between N values.
  - Each boot replays the recording 4 times. Repetition 0 warms the caches; repetitions 1–3 are measured.
  - It is timed with `esp_cpu_get_cycle_count()` (4.17 ns) in three regions of `StrokeController::update()`:
    - `process`: `processData`;
    - `getdata`: the `getData()` copy;
    - `filter`: `processFilterBuffer`.
  - The board prints count, mean, median, p99, min and max per region and repetition. It also prints the physics results and internal-RAM heap (`free`, `min_free`, `largest`). PSRAM is excluded, see Findings, point 4.
  - Logging is silent, the sensor interrupt is detached, and BLE advertises without a client.
- **Runner:** a Raspberry Pi erases and flashes each image, captures the serial log and validates it. Each variant runs twice, in alternating or reversed order with V0.
- **Correctness:** every variant's physics results and sample counts must equal V0's at every N and repetition. All runs passed.
- **Metrics:**
  - the median of the three repetition medians, for `process` and `getdata`;
  - the mean, for `filter` (most calls return at once);
  - the median of the six repetition maxima, for the worst case;
  - the sum of the three regions' maxima, as an upper bound per loop iteration.
- **Noise threshold:** `max(1 %, 3 × |V0 run 1 − run 2| / V0, V0 within-boot spread / V0)`.
  - The same image reproduces within 0.05–0.2 % in `process`, so the 1 % floor applies.
  - Code placement alone moves `process` by up to 0.5 %, `getdata` by up to 3 % and `filter` by up to 6 %.
  - The noise of the worst case (spread of V0's six maxima) is 7–25 µs at N = 6–10.
- **Decision rule:**
  - N = 6–10 decides.
  - A change must be beyond the threshold in both runs.
  - It is then weighed by its absolute gain on the worst case and the mean, against its cost in code clarity and memory.
- **Scope:** the cyclic-filter, BLE and SD paths are not exercised beyond what the replay triggers.

### Variants

N = 6 / 8 / 10, against V0. "Within noise" means inside the worst-case noise of 7–25 µs.

| ID | Change | `process` median | Worst case (`process` max, µs) | Mean total per impulse (µs) | `min_free` | Decision |
| --- | --- | --- | --- | --- | --- | --- |
| V1a | `mutable` median scratch buffer in `Series`, `TSLinearSeries`, `TSQuadraticSeries` | −3.5 / −2.1 / −2.0 % | −8 / −5 / −10 | −31 / −30 / −34 | −0.7 / −1.2 / −1.9 KB | Replaced by the shared helper and TS-owned buffers |
| V1b | Quadratic residue kept as a member, emptied per push | −4.6 / −3.1 / −2.6 % | −42 / −32 / −37 | −33 / −34 / −39 | −0.6 / −1.0 / −1.3 KB | **Adopted** |
| V7 | `coefficientB()` reuses `coefficientA()`'s slope, not a second O(N²) median | −4.3 / −4.3 / −3.7 % | −21 / −38 / −54 | −26 / −37 / −45 | ±0 | **Adopted** |
| V3a | Bounded `Series::reset()` → `clear()` | 0.0 / −0.2 / −0.1 % | within noise | ±1 | ±0 | **Adopted** (simpler) |
| V3b | V3a + unbounded reset → `clear(); shrink_to_fit(); reserve(n)` | +1.2 / +1.2 / +0.5 % | +5 / +17 / −15 | +2 / +2 / −2 | +1.6 KB | Rejected |
| V4 | `getData()` fills `rowerState` in place | `getdata` −58 / −56 / −55 % | −7 / −3 / −1 (bound −25 / −20 / −14) | −13 / −12 / −15 | ±0 | Rejected (see below) |
| V2a | `Series` storage → `std::deque` | +16.7 / +12.4 / +9.3 % | +426 / +432 / +410 | +105 / +107 / +111 | −24 / −28 / −33 KB | Rejected |
| V2b | V2a + iterator loops | +14.3 / +10.1 / +6.7 % | +414 / +412 / +385 | +94 / +90 / +84 | as V2a | Rejected |
| V2c | Bounded `Series` as a mirrored ring (2N buffer, double store) | +2.0 / +1.4 / +0.4 % | −15 / −4 / −10 | +11 / +6 / −1 | −1.6 / −3.0 / −4.3 KB | Rejected |
| V2d | Bounded `Series` as a sliding window over 2N, periodic `memmove` | −0.8 / −0.7 / −1.0 % | −13 / −10 / −4 | −11 / −14 / −21 | −2.1 / −3.4 / −4.8 KB | Rejected |
| V6a | Median prefix max via `std::views::counted` | +1.5 / +1.4 / +0.8 % | within noise | +3 / +5 / +2 | ±0 | Rejected; `take` stays |
| V6b | Median prefix max via the original iterator pair | −0.1 / +0.4 / 0.0 % | within noise | −2 / 0 / −3 | ±0 | Reference; `take` stays |
| V5 | OTA buffer written per byte vs. in one `Update.write()` (separate firmware) | per byte 14.2 % slower: 79.9 vs 69.9 ms per 20 320 B, about 117 cycles per call | — | — | — | **Adopted** (code clarity) |

Reasoning behind the decisions that are not obvious from the numbers:

- **V1b:** it gave the largest worst-case gain of any single change, at low code cost.
- **V7:** a two-line fix that removes a duplicated O(N²) median. Its gain is a constant ~4 %, so it grows with N, and it reaches the worst case in full.
- **V1a, as written:** its gain stayed in typical impulses; the worst case moved only inside the noise. It also costs a lot in the code:
  - `mutable` state written inside `const` methods makes them non-reentrant;
  - every `Series` (28 + 4N instances) carries a buffer that its only `median()` caller never benefits from;
  - it keeps the per-call `Series intercepts` allocation in `coefficientB()`.

  It was replaced by one `medianInPlace(std::span)` helper (in place, `std::totally_ordered`, `std::midpoint` for even counts) at all five median sites. `TSLinearSeries` / `TSQuadraticSeries` own a reserved `medianBuffer` for the slope, intercept and `seriesA` medians. `Series::median() const` keeps a local copy.
- **V4:** about 12–15 µs of a 2.3–4 ms budget. That does not justify a `void getData(RowingMetrics &)` out-parameter, which breaks the codebase's getter convention. Two alternatives keep the getter:
  - `StrokeService` keeps its outputs in a `RowingMetrics` member and returns `const RowingMetrics &`; copy-assignment reuses the capacity;
  - `driveHandleForces` moves out of `RowingMetrics` behind a `const std::vector<float> &` getter.

  A reference or `std::span` member in `RowingMetrics` is not an option: it deletes assignment or dangles. Either alternative is a normal refactor, not a performance fix.
- **V2c / V2d:** custom buffer bookkeeping inside `Series` for at most ~15 µs on the worst case, plus 2–5 KB. V2d's gains sit mostly in regions it does not touch, i.e. in the heap state. This confirms the shift-based FIFO (`vector` + `erase(begin())`) against ring buffers.
- **V2a / V2b:** every indexed read on a `deque` costs a block lookup, and the indexed `calculateA` triples dominate. Iterator walks recover only about 2.5 of the 17 points.
- **V3a / V3b:** bounded resets are too rare to show in time. V3a is adopted because it is simpler and makes no allocation. V3b frees 1.6 KB at the peak but costs 1.2 % in `process`, through the heap layout it leaves behind. Unbounded series therefore keep the swap with a reserved temporary, which also answers the question whether swap is still faster than `clear()`.
- **V6a / V6b:** no measurable difference, so readability decides and `std::views::take` stays.

### Combined result (V9)

V9 contains V7, V1b, V3a (with `TSLinearSeries::reset()` now also resetting `b`, and releasing its slope table when unbounded), the shared median helper with TS-owned buffers, and V5. It ran against V0 in one session (V0, V9, V0, V9).

| N = 6 / 7 / 8 / 9 / 10 | Sum of parts (V1b + V7 + V3a + V1a) | V9 measured | V9 ÷ sum |
| --- | --- | --- | --- |
| `process` median (µs) | −73 / −79 / −81 / −86 / −98 | **−106 / −113 / −123 / −131 / −138** | 1.4–1.5 |
| Mean total per impulse (µs) | −89 / −96 / −102 / −104 / −118 | **−116 / −124 / −133 / −140 / −147** | 1.25–1.35 |
| Worst case, `process` max (µs) | −63 / −65 / −71 / −93 / −113 | **−110 / −135 / −141 / −139 / −159** | 1.4–2.1 |
| Upper bound per iteration (µs) | | −130 / −164 / −165 / −164 / −169 | |
| `min_free` | −1.3 / −1.8 / −2.2 / −2.6 / −3.3 KB | **−0.5 / −0.9 / −1.3 / −1.8 / −2.5 KB** | 0.4–0.8 |

- **The gains do not overlap. V9 delivers more time than the sum of its parts, for less memory.** This holds at every N from 3 to 21: the total gain is 26–51 µs above the sum, and the worst-case gain is never below it.
- **Why, reasoned rather than isolated:**
  - V1a is a pessimistic stand-in for the helper: it kept the intercept allocation and added buffers to every `Series`.
  - With fewer allocations per impulse, the remaining ones (the slope rows, the weighted-average series) work on a calmer heap.
  - The heaviest impulses made the most allocations, so the worst case gains most.
- **Heap:**
  - `min_free` falls by 0.5–2.5 KB at N = 6–10, out of about 115 KB.
  - At N = 16, the double-precision cap, it falls by 4.2 KB, leaving about 95 KB (7.4 KB at N = 15, the former cap).
  - `largest` shows no trend.
- **Also measured:**
  - `getdata` (−3 to −5 %) and `filter` (−16 to −19 %) improve too, although V9 does not touch them: about 3 µs in total, from the heap state.
  - Repetition 0 (cold cache) improves as much as the measured repetitions.

### Precision and optimisation level

Run on the final code (`master` after the changes above) with the same harness: double and float, each at `-O2`, `-O3` and `-Os`, plus the code from before the changes in float. Each image ran twice, and the physics output was identical to the reference in every run:

- the double images reproduce the old V0 results exactly;
- the float images reproduce the old float code's results exactly;
- the `-O2` double image repeats V9's `process` medians within 0.11 %, so the change set measured on the board is the one committed.

The harness sweeps float to N = 21 although the firmware caps float at 18.

**Optimisation level: `-O2` stays.** Change against `-O2`, N = 6 / 8 / 10 (bold: beyond the 1 % threshold):

| Image | `process` median | Worst case (`process` max, µs) | Flash |
| --- | --- | --- | --- |
| double `-O3` | **+3.2 / +3.1 / +1.5 %** (+15 / +22 / +15 µs) | +2 / +25 / +24, within noise | +45 KB |
| double `-Os` | **+1.1 / +2.2 / +2.5 %** (+5 / +15 / +26 µs) | +14 / +21 / +23, within noise | −44 KB |
| float `-O3` | **+1.3 / +1.2 / +1.3 %** (+3 / +4 / +5 µs) | +31 / +11 / +22, within noise | +42 KB |
| float `-Os` | **+9.6 / +10.9 / +12.2 %** (+21 / +31 / +44 µs) | +30 / +49 / +52 | −43 KB |

- `-O3` and `-Os` are slower at the production setting, and neither lowers the worst case. `-O3` converges with `-O2` above N = 12 and is marginally faster only from N = 18, outside the production range.
- `-Os` saves 44 KB of flash but costs up to 5 % in double and 21 % in float at N = 21.
- Heap use is the same within 40 B.
- The ESP32-S3 boards in `platformio.ini` are the only ones this rig can measure. `-O3` on the classic ESP32 boards is untested.
- `-Ofast` was not measured: `-ffast-math` allows reassociation and assumes no NaN or infinity, which changes the results the benchmark has to keep identical.

**Float against double** (final code, `-O2`; mean `process`, and the upper bound of one loop iteration, i.e. the sum of the three regions' maxima):

| N | Double mean / bound (µs) | Float mean / bound (µs) | Float time ÷ double time |
| --- | --- | --- | --- |
| 6 | 488 / 1 027 | 226 / 667 | 0.46 |
| 8 | 730 / 1 260 | 289 / 773 | 0.40 |
| 10 | 1 034 / 1 615 | 362 / 806 | 0.35 |
| 12 | 1 467 / 2 038 | 454 / 1 028 | 0.31 |
| 15 | 2 156 / 2 830 | 612 / 1 182 | 0.28 |
| 18 | 3 174 / 4 059 | 822 / 1 412 | 0.26 |

- **Float advantage:** it saves more as N grows: 54 % at N = 6 and 74 % at N = 18, because the emulated double arithmetic dominates the O(N²) and O(N³) work.
- **Float memory:** float uses much less memory: at N = 15 `min_free` is 124 KB against 93 KB.
- **The changes in float:** they save about as much absolute time as in double: −115 / −120 / −125 µs on the mean at N = 6 / 8 / 10 (−34 / −29 / −26 %), and 185–215 µs on the worst case.
- **Accuracy:** float accuracy against double was not re-measured here; see `limitation.md`.

### Double-precision cap

The firmware allows double up to a cap, selects float automatically above cap − 2, and warns when double is forced above that. Cap 15 was set when the code was slower. The speed-up from the changes buys about one extra data point, so the cap is raised to 16. The mean total is the sum of the three regions' means, and the worst case is the upper bound (the sum of their maxima, a slight overestimate). Double, `-O2`, µs:

| N | Before: mean / worst | After: mean / worst |
| --- | --- | --- |
| 13 | 1 884 / 2 496 | 1 704 / 2 237 |
| 14 | 2 088 / 2 707 | 1 895 / **2 490** |
| 15 | 2 386 / **3 052** | 2 182 / 2 830 |
| 16 | 2 802 / 3 593 | 2 582 / **3 272** |
| 17 | 3 086 / 3 765 | 2 848 / 3 498 |
| 18 | 3 449 / 4 333 | 3 201 / 4 059 |

- **Default-double limit:** it moves from N = 13 to 14, and its worst case stays at 2.5 ms (2 496 µs before, 2 490 µs after).
- **Forced-double limit (compile warning):** it moves from 15 to 16, and its worst case rises by 7 %, from 3.05 to 3.27 ms. That is the only margin spent. Cap 17 would cost +15 % and cap 18 would remove the tiers.
- **Budget:** the recorded calibration datasets never dip below 5.5 ms between impulses (`kayakFirstBlue`; `oldDanube` 6.05 ms), so 3.3 ms fits them. The tight 2.3 ms case in `limitation.md` is only approached by the default tier.
- **Float:** the float cap stays at 18, with a worst case of 1.4 ms.

### Findings

1. **Allocations are not cheap on this target.** One `vector<float>` allocation, copy and free costs about 2 900 cycles (12 µs, V4). Removing per-call allocations is where most of the gains above come from: a nearly constant amount per impulse, independent of N.
2. **The heap state moves code a change never touches.** In variants that change neither region's code, `filter` moved by −24 % to +17 % and `getdata` by −6 % to +1 %. Both are consistent across runs and beyond the placement noise. Gains in untouched regions therefore cannot be credited to a variant on its own; only the combined run shows what survives.
3. **The per-impulse cost depends on code outside the hot path.**
   - 7.2.0 and "before" run equivalent timed code, with identical physics output and timed-function code equivalent to V6b. Yet 7.2.0 is about 50 µs per impulse slower on core 3.3.11 and about 75 µs slower on 3.3.12.
   - A core update alone moved 7.2.0 by 20–34 µs.
   - The best-supported explanation is the heap layout that the surrounding code (120 changed files) leaves for the hot path's 15–25 allocations per impulse. It is not proven; counting allocator cycles with `--wrap=malloc` would settle it.
   - Every allocation removed from the hot path also removes some of this exposure.
4. **PSRAM threshold.** The core sends any `malloc` above 4 096 B to PSRAM (`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=4096`), and the heap figures above cover internal RAM only.
   - From N = 16, the `seriesA` median buffer (C(N, 3) doubles, 4 480 B) lands in PSRAM. That is consistent with the larger step in time from N = 15 to 16, and with the step in V9's heap figures.
   - N = 16 is the double-precision cap, so double at the cap runs with that buffer in PSRAM, and the timings above include it. Float is unaffected up to its cap of 18: its buffer is 3 264 B.
   - On boards without PSRAM, the 20 KB OTA `vector` needs one contiguous internal block. It is reserved once when the update starts.
5. **Side observation (not a performance issue):** the `minBleUpdateInterval` tick broadcasts any non-empty `driveHandleForces`, so a partial force curve from a drive in progress can be sent mid-stroke.

### Not covered

- Per-impulse allocator cycle count, which would prove Finding 3.
- The disassembly and atomics checks (plain loads and stores for the shared flags), planned for the harness phase.
- B8: one shared parameter slot plus a new task per BLE notification. It needs a subscribed BLE client.
- The `bleDeltaTimes` / `sdDeltaTimes` flush policy. The harness has no subscriber and no SD card, so it is decided by reasoning: `clear()` keeps capacity, while the swap allocates on every flush.

### Rebuilding the harness

The harness is kept on the local branch `bench/harness` (one commit on top of `master`, with the Pi scripts in `tools/bench/` and the test design in `docs/benchmark-plan.md`), as the first round's `rapid-benchmark` stash was. The variant branches are deleted; the variant ids above (V0 = unchanged code, V9 = all adopted changes) are labels only. To measure a future change, rebase `bench/harness` onto `master`, apply the change on top, and run it twice next to V0. If the branch is lost, the description below is enough to rebuild it.

- **Firmware changes:**
  - **Replay:** `src/test.array.h` holds the recorded `genericAir` delta times (1 764 impulses), replayed through `SIMULATE_ROTATION` without real-time pacing.
  - **Settings:** `default.settings.h` sets `ENABLE_RUNTIME_SETTINGS true`, so N is read from NVS. Precision follows the profile's compile-time N of 6, i.e. `double`, unless `FLOATING_POINT_PRECISION` is set.
  - **`main.cpp`:**
    - `while (!Serial)` before the run (native USB drops writes until the host opens the port) and `Serial.setTxTimeoutMs(5000)`;
    - silent log level, the sensor interrupt detached, and the sleep check told "connected";
    - after repetition 3, write N + 1 to the `impulseArray` NVS key directly (the setter caps double at 16), print `BENCH_NEXT`, `Serial.flush()`, `delay(100)`, `esp_restart()`;
    - `BENCH_DONE` after N = 21;
    - a panic, watchdog or brownout reset after the sweep has started prints `BENCH_ERROR` and halts.
  - **`StrokeController::update()`:**
    - `esp_cpu_get_cycle_count()` around `processData`, the `getData()` copy and `processFilterBuffer`, stored in fixed arrays;
    - after each repetition the board sorts the samples and prints one `BENCH_SUMMARY` per region (count, mean, median, p99, min, max);
    - then `BENCH_RESULT` (strokes, distance, drag, power, drive and recovery duration, last rev time, force count, all `%.9g`);
    - then `BENCH_HEAP`: `heap_caps_get_free_size`, `_minimum_free_size` and `_largest_free_block` of `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`.
  - **Labels and tests:** each image is labelled with `-D BENCH_VARIANT="<id>"`. A `test/unit/include/esp_cpu.h` stub keeps the unit tests building.
- **Runner:** a Raspberry Pi with `esptool` and `pyserial`. Images are built on the PC and copied over. Per run, the Pi:
  1. erases the chip and flashes `firmware.factory.bin` at 0x0;
  2. opens the port by its `/dev/serial/by-id` path and reopens it after every restart, writing each line with a timestamp until `BENCH_DONE`;
  3. validates the log: one `BENCH_START` per N, complete repetitions 0–3, and every `BENCH_RESULT` and sample count identical to V0's.
- **Pitfalls:**
  - **Download mode:** the S3's native USB re-enumerates on every restart. A 1 200-baud open enters download mode. Leaving it needs an EN pulse with BOOT released after esptool's reset.
  - **Lost lines:** read the port in its own thread. A stalled log write loses the lines buffered in the tty when the board re-enumerates.
  - **Missing factory image:** build each image with a fresh `PLATFORMIO_BUILD_CACHE_DIR`. A shared cache produced images without the factory binary.
  - **ModemManager** must be inactive.
- **Protocol:**
  - build V0 and every variant from the same base;
  - run each variant twice next to V0, alternating or in reversed order;
  - compare per N with the noise threshold and the decision rule above.

---

## Key takeaways

1. **Measure with cycles, on target, and look at the worst case.** The 1 µs timer hid 30–40 µs gains, and the safety limit is the slowest loop iteration, not the mean.
2. **Per-call allocations cost tens of µs per impulse on the S3.** They also make the hot path sensitive to the heap layout left by unrelated code. Keep reusable buffers in the owning object, not `mutable` scratch in `const` methods.
3. **Look for duplicated work first.** The biggest single algorithmic gain was a median computed twice (V7), not a data-structure change.
4. **`vector` + `erase(begin())` stays.** Erasing the first `vector<vector>` row moves only 12-byte row objects. Flat buffers, `deque`, mirrored rings and sliding windows all lose or gain too little for their complexity.
5. **The hot path is still compute-bound at large N.** The O(N²) and O(N³) Theil–Sen medians dominate: the gain is 19 % at N = 6 but only 6 % at N = 21. Further large gains need algorithmic changes to the estimator.
6. **Combine and remeasure.** Changes that each touch the heap can interact. Here they compounded rather than overlapped, which only the combined run could show.
