# Fibonacci Pro (MetaTrader 5 indicator)

**Current version: 1.72.05, `Fibonacci_Pro_26.mq5`, with the script `Fibonacci_Pro_Calibrate.mq5`.** Earlier versions are kept side by side; `CHANGELOG.md` has the version table and the changes in each version.

Install: copy `Fibonacci_Pro_26.mq5` to `MQL5/Indicators`, compile it in MetaEditor, then attach it to a chart. Remove any older copy from the chart first. For the lot-size calibration, also copy `Fibonacci_Pro_Calibrate.mq5` to `MQL5/Scripts` and compile it; run it by dropping it on any chart. Saved drawings, presets and the toolbar position carry over between versions (same files, same format). Zone settings carry over to newer versions. 1.63 can read zone settings saved by 1.64, but 1.62 can't read those saved by 1.63 or 1.64. Zone, price point and risk settings saved by 1.71.01 can't be read by 1.71 or older, price point settings saved by 1.71.02 can't be read by 1.71.01 or older, and Stats settings saved by 1.72.01 can't be read by 1.72. To use the same settings in another terminal or account, use **Share** on the toolbar (1.70; 1.71 fixes its popup): Export in one, Import in the other.

1.62 added sessions, killzones & macros. 1.63 gave every zone its own marker strip, which you can drag into place, and added tooltips on zone lines. 1.64 blends Fib and zone shading, so killzones stay visible over Fib ranges. 1.65 recognises what you draw (FVG, VI, UFVG, SPB, OB, PW, DW, KH, KL, KR) and styles, colours and names it by type and timeframe. 1.66 adds a lot size & risk crosshair: press, drag to your stop, and it shows the volume for your risk per trade. A calibration script measures each symbol's value per lot, for brokers whose contract sizes or tick values differ. 1.67 adds the ICT price points (all 55 levels in 30 rows, plus NWOG) in their own window: they anchor to the minute, can end where price takes them, ray back or hide per chart, and alert. It also numbers new drawings per timeframe and type ("H1 FVG 2 ▲"). 1.68 rays price points back to the chart's first candle, can keep taken lines to the end of their day or week, adds quadrant and octant levels, bold labels, and 120 days back. 1.69 rays a price point forward or drags its end, acts on the one line you click, names the sessions AS, LN and NY on the chart, and looks back 120 days in Zones too. 1.70 shares settings between terminals: Export writes them to one file that every MetaTrader 5 on the computer can open, and Import takes them in another terminal or account. 1.71 fixes the Share popup, which closed as soon as it opened. 1.71.01 runs zone lines to the end of the week or a number of trading days forward, keeps zones from hiding the candles and lines inside them in the hover info, writes the risk tool's numbers on its lines, gives zone lines and Fib levels the ray, hide and row buttons, lets price points be taken only by their own session or the sessions you choose, and adds tabs of your own and single-time rows. 1.71.02 keeps taken price point lines on the chart until the look back drops their day, or casts them forward a number of trading days, lets zone lines stay until the look back drops them too, and looks for zone takes over a zone's whole life. 1.71.03 lets a single-time price point row draw every part of its candle (open, high, low, close, CE, quadrants, octants) and adds an Origin button that scrolls the chart to where a selected line formed. 1.72 adds Stats: a selected line's window that counts how price behaved there since it formed (rejections, reversed trade-throughs, breaks, reactions, roles, gaps, structure shifts, streaks, sessions and other timeframes), with a hold chance for its next test that can show on every line's label. 1.72.01 sets the Stats window's text in points with a size you choose (A- / A+), adds a scroll bar to it, and starts the touch band at 0. 1.72.02 puts each line's hold chance in its hover info, and on D1 and W1 charts a day's profile (which session made its low and high, and how it unfolded) and a week's (the days of its low and high, the daily highs and lows left unswept, up and down closes). 1.72.03 takes the session times of that profile and of Stats from the Sessions zones in the Zones window. 1.72.04 names overlaps in the order their sessions opened (NY/As), gives the profile's times in the broker's server time, and shows a day's info over open chart space on H1 and lower charts. 1.72.05 shows every time in the broker's server time, or New York time as chosen in the Zones window. See `CHANGELOG.md`. The sections below describe the fixes and features introduced in 1.60, which later versions build on.

## Why it sometimes did not attach, or stopped responding

1. **Timeframe switch race.** MT5 can run the new copy's `OnInit` before the old copy's `OnDeinit`. In 1.50 that caused three problems:
   - The new copy found the old copy's `Alive` marker or storage lock, returned `INIT_FAILED` and was removed from the chart, so the tool didn't attach.
   - When the new copy did attach, the old copy's `OnDeinit` then deleted objects by the shared prefix. That removed the new copy's canvases, so drawings vanished until the chart was resized.
   - The old copy's `OnDeinit` also switched `CHART_EVENT_MOUSE_MOVE` off. Toolbar buttons kept working, but press-drag drawing got no mouse events and did nothing.

   **Fix:** each copy now uses instance-unique object names. A new copy waits, without failing, until the old copy has released the workspace marker (a heartbeat) and the storage lock. `OnDeinit` only deletes its own objects, and only removes the marker if it still owns it. A leftover marker restored from a saved profile is recognised as stale and cleaned up.
2. **New drawings could be invisible on the timeframe they were drawn on.** With a customised visibility set, new Fibs inherited that set, which could exclude the current timeframe. Drawing appeared to do nothing. **Fix:** a new drawing is always visible on its drawing timeframe.
3. **Silent refusals.** Messages such as "Drawing limit reached" only appeared in a tooltip, so the tool looked frozen. **Fix:** messages now show for 5 seconds in a status line under the toolbar. The drawing limit is raised from 24 to 64 by default (128 maximum).
4. **Self-repair.** Once a second the tool turns mouse-move events back on if another program switched them off, and recreates its canvas or toolbar if they were deleted from outside.

## Speed

- **No synchronous object calls in hot paths.** `ObjectFind` and `ObjectGet*` wait for the whole chart command queue, and 1.50 called them for every control it built (more than 140 times when opening the colour palette). A local registry of owned objects replaces those calls, and rebuilds send only the properties that changed.
- **Stable controls.** Controls are no longer deleted and recreated on every panel change; stale ones are swept. Reading the edit boxes only touches the panel's own edit boxes, not every object on the chart.
- **Fill layer uploads.** The full-chart fill bitmap is only re-uploaded when its pixels would change, for example not while dragging a Fib that has no fill.
- **One projection per frame.** Each drawing is projected once per frame and the result is shared by rendering, selection and hover. The per-frame copy of every drawing (64 levels with strings each) is gone.
- **Smaller costs.** The OHLC magnet uses one `CopyRates` call instead of three. The colour spectrum uses a linear mix instead of a full HSV conversion per pixel. Hover work is limited to one update per frame, and the chart only redraws when the tooltip changes.

## New features

1. **Candle hover:** an OHLC tooltip shows when the pointer is over any part of a candle (body or wick).
2. **Fib hover:** a tooltip on any level shows the Fib's name, its description, the level, the price on that line and the timeframe it was anchored on.
3. **Opacity slider:** a slider sits next to the opacity number field (Fill tab). It is draggable or clickable, and the fill previews live.
4. **Delete presets:** a Delete button in the Load preset dialog. Click it twice to confirm. The selected preset is highlighted.
5. **Label position:** three dropdowns next to "Show level labels":
   - Above or below the line.
   - Left (origin) or right (end).
   - Fixed at the Fib's end, or floating at the chart edge when the level is rayed.

   The defaults reproduce the 1.50 placement.
6. **New Fib modes:**
   - Press-drag-release draws a Fib with the last used levels, as before.
   - A single click draws a horizontal line: one boundary level on (0%), all others off, and the origin snapped to the nearest OHLC point (radius set by `InpLineSnapPixels`), rayed right.
   - To move the line, drag its origin handle (time and price) or drag the line itself (price only). It re-snaps to OHLC and both anchors move together, so it stays horizontal. A plain click or double-click never moves it.
   - Horizontal lines never replace the "last used" Fib template.
7. **Higher timeframes:** every timeframe toggle on the Visualization tab is now enabled, including those above the drawing timeframe. There is also a new "All timeframes" button.

## New inputs

| Input | Default | Meaning |
|---|---|---|
| `InpLineSnapPixels` | 20 | OHLC magnet radius for single-click horizontal lines and moving them |
| `InpMaximumSetups` | 64 | Drawings per workspace (1..128) |
| `InpHoverCandleInfo` | true | Candle OHLC tooltip |
| `InpHoverFibInfo` | true | Fib level tooltip |

Level labels now use a fixed 15 px font height, so their size no longer depends on the Windows font scaling setting.

## Verification

MetaEditor is not available on Linux. `tests/` contains a mock-MQL5 harness: `translate.py` rewrites the source as C++ against stubbed MT5 APIs (`mql5_stubs.h`), `mql5_defaults.h` gives every MT5 function an inert default, and `test_common.h` holds the fakes both test programs share (chart objects, clock, files in memory, and a market with symbols, quotes and an account). `tests.cpp` checks the indicator:

- the 1.61 behaviour (defaults, label placement, masks, list);
- calendar, daylight-saving and broker-clock conversion, including the US/EU mismatch weeks;
- time entry parsing and trading-day mapping;
- the default zone list and the zone settings file round trip, including reading 1.62 settings;
- occurrence building (weekends, upcoming zones) and exact M1 highs and lows;
- liquidity sweeps and holiday detection;
- alert deduplication and the live state on the Zones button;
- compositing of translucent layers;
- blended shading: zones over Fib ranges, the cut-through, timeframe order, fading on lower timeframes and gradients;
- drawing types: the detection rules on every pattern, styles, timeframe colours and widths, names, creating a drawing with the mouse;
- the used state, the Fibo levels tools (sort, move, all widths, level groups, defaults), built-in presets and the list's Used switch;
- marker strips for every marker position: separate strips, Auto and Fixed stacking, and drag to place with Esc to undo;
- line tooltips: midline, extended high and low with their taken status, range box edges and opening price;
- an end-to-end render smoke test;
- the Zones window: tabs, edits, popups, palette, presets and apply;
- price points:
  - the default list (all 55 levels) and the settings file;
  - every window on the broker's clock, including daylight-saving weeks, NWOG and the week-open choice;
  - occurrences over trading days, weeks and months;
  - prices to the minute: windows, opens, gaps, FPFVG, FPOB, and periods from H1 candles;
  - taken levels: highs, lows, opens that price must leave first, CEs and fills, minute candles across a weekend, and hourly candles refined to the minute;
  - alerts, once per level;
  - drawing: line ends, dim, hide and keep, ray back, zone shading, merged and stacked labels, arrows and pinned names;
  - hover info, and selecting a level to ray it back or hide it on one chart;
  - the window: tabs, table edits, sorting (including a click that arrives before the table is rebuilt), dropdowns, colour, the options popup, presets, OK and Cancel;
  - the toolbar button and the shortcut;
  - ray back to the chart's first candle, also while the view is before the level;
  - taken lines to the take, the end of that day or the end of that week, globally and per row, for lines and zones;
  - quadrants and octants: switches, prices, style, labels, hover, taken levels and alerts;
  - bold labels for every row or per row;
  - 120 days back, and M5 candles where the terminal's M1 history ends;
  - ray forward, and an end dragged by hand (with the mouse, Esc, the limit at the level's start, Reset end), for lines, zones and range boxes;
  - the buttons acting on one line (a gap, FPFVG or FPOB as one), and the rays and hides 1.67 and 1.68 saved;
  - names on the chart (AS, LN, NY), and older settings taking them;
  - the settings file of 1.69 (schema 3), and reading the 1.68 and 1.67 ones; the chart's file of rays, hides and ends, and a damaged one;
- zones 120 days back, and M5 candles for their ranges and takes where the terminal's M1 history ends;
- shared settings: what is exported (and what never is), the file read back in full, the previous file kept, importing into another account with its own broker clock (or the file's), the parts chosen, presets replaced with backups, damaged, truncated and newer files, a damaged part, presets named like paths, a part that can't be saved, the Share button and popup (it stays open through the frames that follow a click, an import and an export, and opens below the status line), the folder box, the second click Import asks for, and the start-up hint;
- 1.72.05:
  - the clock times are shown in: server time to start with and New York when chosen, for price point and zone hover info, status messages, intraday candles and the day profile (worked out again at once), Stats (its times, when the line formed, tests by hour), zone alerts and the Zones button's clock; a server behind New York; its buttons in the Zones window (previewed at once) and its bit in the zone settings file (older files reading server time);
  - checked by mutation: 28 changes to the new code, all caught;
- 1.72.04:
  - overlaps named in the order their sessions opened (NY/As when New York runs into Asia, As/NY the other way, three at once), a high formed in New York and Asia's overlap, and the profile's times in server time;
  - the day's info over open chart space: on H1 and lower only, as a D1 chart shows it, Zones on or off, none over a weekend or with its switch off, through the hover with no other hover info on; its switch in the Zones window (previewed at once) and in the zone settings file (a spare bit, older files reading it on);
  - checked by mutation: 22 changes to the new code, all caught;
- 1.72.03:
  - session times from the Sessions zones: the names that count (Asian or Asia, London, New York or NY, as typed), switched off and with Zones off, only the Sessions group, the first zone of a name, a renamed session keeping its own times, a session set to one time never open;
  - the day's parts and the profile with other times (an overlap, the gaps between sessions, after the last one closes), worked out again when the times change, and the starting times leaving everything as it was; Stats' session of a moment with them;
  - checked by mutation: 27 changes to the new code, all caught (two only once tests were added for them);
- 1.72.02:
  - hold chances in the hover info of a price point line, a zone line and a Fib level (as their labels have them, with the labels off too), none for a session's range box, "still reading" until the study's first reading ends (for the lines it reads), and the study running for hover info alone;
  - a day's profile: the parts of its day at each boundary (and the hours after 17:00 at a day's start and end), the low and high in either order, in an overlap, on one candle, on a flat day, a part taking both in turn, the path, 5- and 15-minute candles where minutes run out, candles that don't make the day's high and low, and other timeframes left as they were;
  - a week's profile: the days of its low and high (one day making both), the daily highs and lows left unswept (a level only reached left unswept, none left), up, down and flat closes and the longest runs, and every line shown;
  - checked by mutation: 58 changes to the new code, all caught (two only once tests were added for them);
- 1.72.01:
  - the touch band from 0: its defaults and steps (pips and ATR), a candle that has to reach the line itself (from below and from above), any way past it a sweep, away / risk leaving out a rejection that had nothing to risk, and 1.72's settings file read (its default band moving to 0, any other kept, the text at 10 pt); the new file's text size, and bands and sizes out of range refused;
  - the text: in points, measured against 1.72's 12 px, the window and its layout growing with it, A- / A+ (saved, stopping at 8 and 20 pt), a chart too narrow (the text gives way), a screen at 150%, the panel's own scale, and a terminal that can't measure text;
  - scrolling: the wheel anywhere over the window (by its own coordinates or where the pointer last moved, three rows a notch, a touchpad's part of one), and the scroll bar's arrows, track and thumb (a row, a page, a drag in proportion and held at the ends, a drag begun part way down; held arrows and track repeating until the pointer leaves or the thumb reaches it; a release only a click reports; a click with no press before it; nothing to do when it all fits);
  - checked by mutation: 73 changes to the new code, all caught (one of them only once a test was added for where the thumb sits at the end);
- 1.72:
  - the rules match the approved prototype exactly on its sample (every test, gap, near miss, role and timeframe verdict, with the band in pips and in ATR), and hand-made candles pin each rule: a touch, the start once price has left, a reversed trade-through, a trade-through and the role it flips, one still waiting for its next candle, a gap through, the decision distance as its own setting, a zone's two edges, a structure shift only before price closes back through, SPB, UFVG and opening gaps, a gap variety switched off, and streaks (ended by a trade-through even when price comes back to the same side);
  - timeframes, sessions, a pip on 2-, 3- and 5-digit symbols, the candle still forming left out, the settings steps, the hold chance and the study's rates; the settings file (checked when read, a damaged one refused);
  - the Stats button and window from a price point line, a zone line and a Fib level: where each line starts and ends (taken, kept on, dragged, rayed back or forward; a zone's opening line; a session's range box is no line), the timeframes read and what each said, every tab drawn, events and rows that scroll the chart, the wheel, settings (saved, the decision distance kept out of the band, ATR, timeframes picked, gap varieties), marks on the chart, Esc, other windows and the tool hidden closing or hiding it, and the windows it waits for;
  - the study on the prototype's sample: each retest's group (by H4, or by the line's own earlier rejections), the line's weighted record, its hold chance in the window and on its label, and an FVG, OB or gap zone read once; and the Stats part of the shared settings file;
  - every rule and part of the window checked by mutation: 97 of 101 changes to the new code are caught; the other four change nothing on real candles;
- 1.71.03:
  - single-time rows: the opening price alone as before, or the whole candle (its length, every part, where each line starts, while it forms, its takes, names, hover info, the parts and options in the window, the file), and back to a range;
  - the Origin button for price points, zone lines and Fib levels (where it scrolls to, auto scroll, the buttons' layout), the list's go-to, and a time before the chart's history;
- 1.71.02:
  - taken price point lines cast forward (over weekends, from the day of the take) or kept until the look back drops their day at 17:00 New York, in Parameters and per row, their look, hover info, the window and the settings file (reading 1.71.01's);
  - zone lines kept until Days back drops them: to the right edge, takes tracked and drawn faint, the options popup, hover info, culling and the end-of-day drop;
  - zone takes over a zone's whole life: the first week and the last day by the minute, the hours between refined to the minute or five minutes, the hour without either, the 50% line over whole hours, stretches with no candles, and the forming minute read again;
- 1.71.01:
  - zone line ends: until taken (the 50% line too), the end of the day or week, cast forward over weekends, ends the chart can't place yet, the options popup, and the settings files (reading 1.71's too);
  - hover: lines before candles before the inside of a zone, the zones a candle is in, and lines on one pixel listed together, each once;
  - the risk lines: colours, the side their numbers sit on for a long and a short, numbers kept apart, the shading switch and its file;
  - zone lines and Fib levels: selecting them, ray back and forward, hide and show again, Row and Edit, the dragged end (Esc, Reset end), culling, their files (damaged, from another copy), and the selection kept through rebuilds;
  - price points taken by any session, their own session or the sessions chosen, for minute candles, older hours and the newest candles; tabs of your own (add, name, delete, rows moved, files); single-time rows, and back to a range;
- numbered drawing names per timeframe and type, and duplicates;
- lot size & risk: the volume calculation (rounded down, commission, minimum and maximum volume, and a 20,000-case check that the loss never exceeds the risk and is never a whole step short of it), the four risk modes, sides and entries at market and at a chosen price, targets, the value of a lot by each method with currency conversion, calibration, the settings files, the Risk window, and the measurement made with the mouse from start to finish.

`calib_tests.cpp` runs the calibration script against a fake terminal: the measured values, merging with an existing file, the readable report, the backup, the rule that two agreeing sources outvote the third, and the failure cases (not logged in, no quotes, a calculation the terminal refuses, a damaged file).

```bash
cd tests && python3 translate.py ../Fibonacci_Pro_26.mq5 fp5.cpp && g++ -std=c++17 -fsyntax-only -Wall fp5.cpp
```

```bash
g++ -std=c++17 -w -fsanitize=address,undefined tests.cpp -o tests && ./tests
```

```bash
python3 translate.py ../Fibonacci_Pro_Calibrate.mq5 calib.cpp && g++ -std=c++17 -fsyntax-only -Wall calib.cpp
```

```bash
g++ -std=c++17 -w -fsanitize=address,undefined calib_tests.cpp -o calib_tests && ./calib_tests
```

This catches typos, wrong signatures and logic errors. It does not replace a MetaEditor compile and a test on a live chart.
