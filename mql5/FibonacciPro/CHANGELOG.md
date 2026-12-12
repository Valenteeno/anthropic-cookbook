# Fibonacci Pro changelog

Each version is kept as its own source file, so any version can be installed or compared without git:

| Version | File | Status |
|---|---|---|
| 1.72.05 | `Fibonacci_Pro_26.mq5` + `Fibonacci_Pro_Calibrate.mq5` | **Current.** 1.72.04 with every time shown in the broker's server time, or in New York time as chosen in the Zones window (Visualization). The calibration script is unchanged (1.66). |
| 1.72.04 | `Fibonacci_Pro_25.mq5` | Kept unchanged. Commit `e8643ec`. 1.72.03 with session overlaps named in the order their sessions opened (NY/As), the day profile's times in the broker's server time, and the day's info over open chart space on H1 and lower charts. |
| 1.72.03 | `Fibonacci_Pro_24.mq5` | Kept unchanged. Commit `75ce45e`. 1.72.02 with the session times of the day profile and of Stats taken from the Sessions zones (Asian, London, New York), on or off. |
| 1.72.02 | `Fibonacci_Pro_23.mq5` | Kept unchanged. Commit `7930a07`. 1.72.01 with each line's hold chance in its hover info, and a day's and a week's profile in the candle hover info on D1 and W1 charts. |
| 1.72.01 | `Fibonacci_Pro_22.mq5` | Kept unchanged. Commit `3aaaf13`. 1.72 with larger Stats text you can size (A- / A+), a scroll bar in the Stats window, and the touch band starting at 0. |
| 1.72 | `Fibonacci_Pro_21.mq5` | Kept unchanged. Commit `5da7418`. 1.71.03 with Stats: a window that counts how price behaved at a selected line (tests, rejections, reversed trade-throughs, breaks, reactions, roles, gaps, structure shifts, streaks, sessions, other timeframes), a hold chance for its next test, and that chance on line labels. |
| 1.71.03 | `Fibonacci_Pro_20.mq5` | Kept unchanged. Commit `673780a`. 1.71.02 with single-time price point rows that can draw every part of their candle, and an Origin button that scrolls the chart to where a selected line formed. |
| 1.71.02 | `Fibonacci_Pro_19.mq5` | Kept unchanged. Commit `f994292`. 1.71.01 with taken price point lines cast forward or kept until the look back drops them, zone lines kept until the look back drops them, and zone takes looked for over a zone's whole life. |
| 1.71.01 | `Fibonacci_Pro_18.mq5` | Kept unchanged. Commit `acaf71c`. 1.71 with zone lines to the end of the week or cast forward, hover info that a zone never hides, risk numbers written on their lines, ray/hide/row buttons for zone lines and Fib levels, price points taken by session, tabs of your own and single-time rows. |
| 1.71 | `Fibonacci_Pro_17.mq5` | Kept unchanged. Commit `2bcdac2`. 1.70 with the Share popup fixed: in 1.70 it closed as soon as it opened. |
| 1.70 | `Fibonacci_Pro_16.mq5` | Kept unchanged. Commit `1d403ab`. 1.69 with settings shared between terminals (the Share button). Its Share popup closes as soon as it opens: use 1.71. |
| 1.69 | `Fibonacci_Pro_15.mq5` | Kept unchanged. Commit `df9de19`. 1.68 with price points rayed forward, ends dragged by hand, buttons that act on one line, AS/LN/NY session names, and zones 120 days back. |
| 1.68 | `Fibonacci_Pro_14.mq5` | Kept unchanged. Commit `20a63e4`. 1.67 with price point ray back to the chart's history, taken lines to the end of their day or week, quadrants and octants, bold labels and 120 days back. |
| 1.67 | `Fibonacci_Pro_13.mq5` | Kept unchanged. Commit `491af21`. 1.66 with ICT price points and numbered drawing names. |
| 1.66 | `Fibonacci_Pro_12.mq5` | Kept unchanged. Commit `f3625ea`. 1.65 with a lot size & risk crosshair, and a calibration script for it. |
| 1.65 | `Fibonacci_Pro_11.mq5` | Kept unchanged. Commit `b9395f4`. Drawings typed automatically (FVG, VI, UFVG, SPB, OB, PW, DW, KH, KL, KR), coloured by timeframe. |
| 1.64 | `Fibonacci_Pro_10.mq5` | Kept unchanged. Commit `bece2ee`. Fib and zone shading blended, so killzones stay visible over Fib ranges. |
| 1.63 | `Fibonacci_Pro_9.mq5` | Kept unchanged. Commit `e083f0a`. Separate marker strips you can place, and tooltips on zone lines. |
| 1.62 | `Fibonacci_Pro_8.mq5` | Kept unchanged. Commit `cae310b`. 1.61 plus sessions, killzones & macros. |
| 1.61 | `Fibonacci_Pro_7.mq5` | Kept unchanged. Built on 1.60. |
| 1.70 | `Fibonacci_Pro_6.mq5` | Reverted. Recoverable from git history at commit `77f8a8d`; reverted in `cdcad53`. |
| 1.60 | `Fibonacci_Pro_5.mq5` | Kept unchanged. Commit `5d7bcca`. |
| 1.50 | `Fibonacci_Pro_4.mq5` | Original upload. |

All versions read and write the same drawings file, presets and toolbar layout. Moving back to an older version has limits:
- 1.60 opens files with up to 128 drawings.
- 1.50 opens files with up to 24 drawings.
- With more drawings than that, the older version falls back to its last backup.
- Zone settings and zone presets saved by 1.63 or 1.64 can't be read by 1.62 (details under 1.63).
- 1.63 reads zone settings saved by 1.64 and ignores the two settings 1.64 adds.
- Drawings saved by 1.65 open in every earlier version (details under 1.65).
- 1.66 keeps its risk settings in separate files, so 1.65 opens everything 1.66 saves.
- 1.67 keeps price point settings in separate files, so 1.66 opens everything 1.67 saves.
- Price point settings saved by 1.68 can't be read by 1.67 (details under 1.68).
- Price point settings saved by 1.69, and the price points it rays, hides or extends on a chart, can't be read by 1.68 or 1.67 (details under 1.69).
- Zone settings and zone presets with more than 60 days back can't be read by 1.68 or older.
- 1.70 and 1.71 save their settings exactly as 1.69 does, so 1.69 opens everything they save. Older versions ignore the shared settings file.
- Zone, price point and risk settings, and zone and price point presets, saved by 1.71.01 can't be read by 1.71 or older (details under 1.71.01). Its drawings file is the same as before.
- Price point settings and presets saved by 1.71.02 can't be read by 1.71.01 or older. Its zone settings and presets can, unless a zone uses Look back (details under 1.71.02).
- 1.71.03 saves its settings as 1.71.02 does; 1.71.02 reads them unless a price point row of type Candle draws more than its open.
- 1.72 saves every file as 1.71.03 does, plus a Stats settings file that older versions don't open. Their Share skips its Stats part.
- Stats settings saved by 1.72.01 can't be read by 1.72, which falls back to its backup or its defaults (details under 1.72.01). Every other file is as 1.72 saves it.
- 1.72.02 and 1.72.03 save every file as 1.72.01 does.
- 1.72.04 and 1.72.05 keep a zone setting each in spare bits of the zone settings; every version reads those files, older ones ignoring them.

## 1.72.05

The toolbar shows 1.72.05; the indicator's properties in MetaTrader show 1.72.

**Times in the broker's server time, or New York time.** Every time the tool shows is now on one clock, chosen in the Zones window, Visualization, **Times in: Server / New York**. Server, the time on the chart's own axis, is the setting to start with.
- It covers the hover info of price points (formed, taken, filled, how far a taken line runs, a single time's candle), of zones (when a line was taken, the zone's times) and of candles (intraday times and the D1 profile); Stats (every time in its tabs, when the line formed, tests by hour); zone alerts; status line messages (Origin, an end dragged by hand); and the clock in the Zones button's tooltip.
- 1.72.04 and earlier showed most of these in New York time (1.72.04's day profile already in server time).
- Zone and session times are still entered in New York time, in the Zones and Price points windows, which also still show the clock both ways ("Now: New York 10:15 = server 17:15").
- Trading days keep their dates (a zone's day, a D1 candle's date, "Name + day" labels), and a Fib drawing's anchor times in Properties stay server time, as before.

**Files:** the clock is another spare bit of the zone settings (set for New York). Every version reads these files, older ones ignoring the bit, and a file from an older version reads as server time.

## 1.72.04

The toolbar shows 1.72.04; the indicator's properties in MetaTrader show 1.72.

**Overlaps named in the order their sessions opened.** Where New York still runs when Asia opens (New York set to end after Asia's start in the Zones window), the profile reads **NY/As**, and a high or low formed then is NY/As's. 1.72.03 called that overlap As/NY. As/Ldn and Ldn/NY read as before.

**Profile times in the broker's server time.** The times of the day's low and high in the D1 hover info (Profile) are now the broker's server time, the time the chart's own axis shows. 1.72.02 and 1.72.03 gave New York time. Which session a moment is in is still worked out from the Sessions zones' times (entered in New York time) and the broker's clock set in the Zones window (Parameters, Broker time), so a session's start and end fall where the zones draw them.

**The day's info over open chart space (H1 and lower).** On M1 to H1 charts, hovering open chart space, with no candle, line or zone under the pointer, shows the info of the day there, as a D1 chart does: weekday and date, open, high, low, close, range, profile and path.
- Its switch: Zones window, Visualization, **Day info in open space (H1 and lower)**. On to start with. It works whether Zones is on or off.
- Above H1, and over the weekend, it shows nothing.

**Files:** the new switch is a spare bit of the zone settings (set when it is off), as 1.63's Fib-shading settings were added. Every version reads these files, older ones ignoring the bit, and a file from an older version reads as on.

## 1.72.03

The toolbar shows 1.72.03; the indicator's properties in MetaTrader show 1.72.

**Session times from the Zones window.** The day profile (D1 hover info) and Stats now take the times of Asia, London and New York from the Sessions zones named **Asian** (or Asia), **London** and **New York** (or NY), whether those zones are switched on or not, and whether Zones is on at all. Change a session's start or end in the Zones window (Sessions) and both follow, while you edit too.
- To start with the times are as before: Asian 19:00-04:00, London 03:00-12:00, New York 08:00-17:00, New York time. With them, nothing changes.
- Only the Sessions group counts, and the first zone of each name: London AM, London PM or a killzone named London don't change London. A session whose zone is renamed or deleted keeps its starting times.
- Overlaps follow the times: the profile names both sessions while both are open (As/Ldn, Ldn/NY).
- Times that leave a gap between sessions: a moment in the gap belongs to the session that opened last that day, and before any has (17:00 to Asia's open, say), to the first to open. Stats counts it the same way, its trading day starting at 17:00 New York. With the starting times the only gap is 17:00-19:00, which stays Asia.
- A session whose start and end are the same is never open.

**Files:** unchanged; 1.72.02 opens everything 1.72.03 saves.

## 1.72.02

The toolbar shows 1.72.02; the indicator's properties in MetaTrader show 1.72.

**Hold % in the hover info of lines.** Price point lines and zones, zone lines, Fib levels and lines you drew show a **Hold** line under their price (a zone's under its size): the chance their next test holds, as Stats works it out ("Hold  72% next test"). It is the number the labels show when Hold % on line labels is on.
- The Stats study now runs whenever lines show hover info. Before, it ran only while the Stats window was open or Hold % on line labels was on. It reads every line in the background, in small slices, and again every five minutes.
- Until its first reading is done, a line it reads shows "Hold  study still reading".

**Daily candles (D1 chart).** The hover info starts with the day of the week ("Tue 2026.12.08") and adds two lines:
- **Profile:** which part of the day made its low and its high, with the New York time, in the order they formed: "Ldn LOD 05:12 → Ldn/NY HOD 10:15".
- **Path:** how the day unfolded: the part it opened in, then each part that took the day's low (LL) or high (HH) as it stood then: "Asia › Ldn LL › Ldn/NY HH".
- The parts, New York time: **Asia** from the day's open to 03:00, **As/Ldn** 03:00-04:00 (both open), **Ldn** 04:00-08:00, **Ldn/NY** 08:00-12:00 (both open), **NY** 12:00 to the close. On brokers whose day opens at 19:00 or 20:00 New York (brokers on GMT), the hours after 17:00 at the end of a day count as NY.
- One candle that made both the high and the low: "Ldn HOD+LOD 06:00". In the Path, both on one candle read low first when it closed up, high first when it closed down.
- Worked out from the day's minutes. Where the terminal has none that far back, from its 5, 15, 30 or 60-minute candles, the first whose high and low are the day's; from 15 minutes up the Path says which ("(M15)"), and the times are those candles' starts. With none of them: "Profile  no intraday candles".

**Weekly candles (W1 chart).** The hover info starts "Week of 2026.12.07" (its Monday) and adds four lines:
- **Week:** the days that made the week's low and high, in the order they formed: "Wed LOW → Thu HOW"; "Wed HOW+LOW" when one day made both.
- **Unswept:** the daily highs (H) and lows (L) that no later day of that week traded through: "Thu L", or "none". The week's own high and low are left out (Week names them), and so are the last day's (no day came after it). A later day that only reached a level, without trading through it, leaves it unswept.
- **Closes:** how many days closed up and how many down (and flat, when any): "3 up · 2 down".
- **Longest:** the longest run of up days and of down days: "2 up · 1 down".

**Hover info no longer cut off.** It was drawn at most about nine lines tall, so longer hover info (lines drawn on one another, listed together) lost its last lines. It now has room for about 28.

**Files:** unchanged; 1.72.01 opens everything 1.72.02 saves.

## 1.72.01

The toolbar shows 1.72.01; the indicator's properties in MetaTrader show 1.72.

**Stats: larger text, in a size you choose.**
- The window's text (descriptions, tables, figures, events) is now set in points, as the panel's own labels are, so it follows Windows' display scaling. It starts at 10 pt. 1.72 drew it at a fixed 12 pixels, which came out smaller than the labels, and smaller still on a scaled screen.
- **A-** and **A+**, beside the close button, set it from 8 to 20 pt. The size is saved with the other Stats settings and every chart of the workspace uses it.
- The tables, figures and timelines grow with the text, and the window grows wider with them, as far as the chart allows. On a chart too narrow for that, the text is made smaller to fit, so nothing is cut off.

**Stats: scrolling.**
- A scroll bar on the right of the window: an arrow moves a row, a click on the bar above or below the thumb moves a page, and the thumb can be dragged. Holding an arrow, or the bar, keeps it moving.
- The mouse wheel scrolls three rows a notch anywhere over the window. In 1.72 it worked only over the tables and text, and relied on where MetaTrader reported the wheel turned; now where the pointer last moved counts too. A touchpad's part of a notch moves its share.

**The touch band starts at 0**, and 0 is the default: a candle has to reach the line itself to touch it, and any way past the line makes the rejection a sweep. Steps: 0, 0.5, 1, 1.5, 2, 3 ... 50 pips, or 0, 5, 10 ... 50% of ATR(14). **Decided at** keeps its own setting (2 pips, or 20% of ATR, to start with).
- A rejection that reached the line and went no further has nothing to risk with no band, so **Away / risk** leaves it out (it shows -).

**Files:** the Stats settings file is schema 2, which adds the text size. 1.72.01 reads 1.72's file: a touch band at 1.72's default (1 pip, or 10% of ATR) moves to 0, any other band is kept, and the text starts at 10 pt. 1.72 can't read a schema 2 file: it falls back to its backup or its defaults. Share carries the Stats part as before. Every other file is as 1.72 saves it.

## 1.72

The toolbar and the indicator's properties in MetaTrader show 1.72.

**Stats: how price behaved at a line.** The buttons of a selected line have a new one, **Stats**, after Origin. It opens a window that reads every closed candle of the line's life and counts what price did there. It works for price point lines, an FVG, OB or gap zone (its bottom and top), zone lines (high, low, 50%, opening price), Fib levels and horizontal lines you drew.
- **The line's life:** from where it formed to where it ends by its own setting (taken, end of day or week, cast forward, look back, an end dragged by hand), or to now when it runs on or is rayed forward. Rayed back, it is read from the chart's first candle (at most 60,000 candles per timeframe, the newest). A zone's high and low form at the candle that made them; its 50% line at the later of the two.
- **Read on** the chart's timeframe (marked *), or M1, M5, M15, M30, H1, H4 or D1. The candle still forming is not read.
- It reads the line again every 10 seconds, so new candles count. The footer says how many candles were read.

**The rules** (as in the prototype, with your answers):
- **Touch band:** 1 pip either side of the line to start with (it can't go lower), or a share of ATR(14) of the timeframe read: Pips or ATR. A candle that reaches the band touches the line.
- **Decided at:** a close this far from the line has left it. It is a setting of its own: 2 pips, or 20% of ATR, to start with. It never sits inside the band (widening the band moves it out too).
- **Test:** one visit to the line, from the first candle at the band to the first close past the decision distance. Several candles at the line are one test, with how many there were. Tests start once price has first left the line it formed at.
- **Rejection:** a test that leaves on the side price came from: from above it is bullish (held as support), from below bearish (held as resistance). A touch stays within the band, a sweep goes further through and still closes back, and a **reversed trade-through** is a candle that closed through followed by one that closed straight back: the pair counts as one rejection.
- **Trade-through:** a close through that the next candle didn't reverse. It flips the line's role. It came with **displacement** when its body is at least 1.5 times the average of the 20 before it; its **follow-through** is how far price kept going past the line within 12 candles; it **failed later** when price closed back within 6 candles.
- **Reaction:** after a rejection, the furthest price got from the line before it came back to the band, within 12 candles. **Away / risk** divides it by how far the rejection went through the line plus one band.
- **Near miss:** price turned within 3 pips of the band without reaching it, then moved at least the reaction threshold (10 pips) away. Not a test.
- **Market structure shift:** after a rejection, a close beyond the last swing on the other side, within 20 candles, before price closes back through the line. A swing high has lower highs on both sides: 1 candle each side to start with.
- **Streak:** back-to-back rejections, reversed trade-throughs included; a trade-through ends it. At least 2 to start with.
- **Gaps over the line:** FVG, UFVG, VI, SPB, IFVG (an FVG closed through), BPR and opening gaps, each counted once as its most specific variety. Each can be switched off.

**Tabs:**
- **Summary:** tests, held and broke, the hold chance, how often rejections reacted, the streak running now, every test in order, and where price is now.
- **Rejections:** touches, sweeps and reversed trade-throughs per side, candles at the line, how far through, how far away, the stop that outlasted them all, and each one.
- **Reversed TTs:** how many, the **trap rate** (the share of closes through this line that the next candle reversed), how far they closed through and back, what came next, and next to the other kinds of rejection.
- **Trade-throughs:** displacement, follow-through, failed later, and whether the retest from the other side held.
- **Reactions:** the reaction ratio (rejections that moved at least the set pips away, divided by all rejections), median and largest moves, in ATRs, away / risk, how long to the furthest point and back, targets of 5 to 30 pips reached, and by kind, by order in a role, by session and by what the highest timeframe said; near misses.
- **Roles:** the line's support and resistance periods on a timeline, the tests of each, every flip and whether its first retest held.
- **FVGs**, **Structure** (structure shifts by kind of rejection), **Streaks** (each streak and what came after), **Sessions** (Asia, London and New York, and tests by hour).
- **Timeframes:** each test of the timeframe read looked up on the timeframes picked (M1, M15 and H4 to start). A higher one agrees when its own test over that moment ended the same way, and negates it when that test broke through or turned the other way; a lower one agrees when it shows the same rejection inside. The rejections every timeframe saw, each pair of timeframes, and what happened next after an agreed and a negated rejection.
- **Events:** every event in time order.
- A click on a row with a time (an event, a rejection, a gap...) scrolls the chart there and marks the candle. The mouse wheel scrolls a tab.

**Hold chance for the next test.** The study's rate for lines like this one (by the highest timeframe that has shown a rejection), which counts as much as 5 tests, moved by the line's own tests: each counts once, plus once for every higher timeframe that agreed with it. The **study** reads every line on the chart in the background the same way (price point lines and zones, zone lines, Fib levels and lines drawn, as far as the chart has read them) and counts how often each held its next retest, grouped by the highest timeframe that had shown a rejection before it. Rates are smoothed (one held and one broken added), and a family (price points, zone lines, Fib levels) uses its own rate once it has 30 retests, else every line's. It is read again when what it depends on changes, and every five minutes.

**Hold % on line labels** (the window's footer; off to start): the chance after the names of price point lines and zones, Fib levels and the zone opening price, and at the end of zone high, low and 50% lines. Every chart of the workspace follows it.

**Marks on the chart** while the window is open (its footer): the band and the line's role (red as resistance, green as support), each rejection's triangle and number, trade-throughs, where reversed trade-throughs closed through, structure shifts, gaps over the line, near misses, the candle clicked, and in the Timeframes tab the highest timeframe's candles behind.

Esc closes it, and so does opening another window. It doesn't open while Properties, Zones, Risk or Price points is open.

**Files:** the Stats settings have a file of their own for the workspace (`<server>_<login>_<workspace>.stats`), which every chart of the workspace shares. **Share** carries them as a fifth part, **Stats**. Every other file is as 1.71.03 saves it, so 1.71.03 opens everything 1.72 saves.

## 1.71.03

The toolbar shows 1.71.03; the indicator's properties in MetaTrader show 1.71.

**A single time: every part of its candle.** A price point row with the same start and end (type Candle, such as Midnight open) now offers every part in the Parts column: O, H, L, C, CE, 1/4 and 1/8.
- With only O on, it draws the opening price at that time, exactly as before.
- With any other part on, it reads the whole candle that starts at that time: its open, high, low and close, the 50% of its range (CE), and its quadrants and octants.
- How long the candle is: the row's ... options, **Candle**: 1 min, 5 min, 15 min, 30 min, 1 hour or 4 hours. A row made by giving a range the same start and end starts at 1 hour, so 10:00 is the 10:00 hourly candle.
- Each line starts where it formed: the high at the minute of the high, the close and CE at the candle's close. While the candle is open, its open, high and low show as they are so far; its close, CE, quadrants and octants once it has closed.
- Taken, from the candle's close on: the high and the low when price trades through them; the open and the close once price has left them and comes back; the CE, quadrants and octants when price reaches them.
- Named after the row ("Ten high", "Ten low", "Ten close"); the open keeps its own line name. The hover info says which candle: "Candle: 10:00 to 11:00 New York".
- In a row's options the type **Open** is now called **Candle**.
- Typing a different end makes the row a range again, with the parts a range can draw (H, L, CE, 1/4, 1/8) kept.

**Origin: scroll the chart to where a line formed.** The buttons of a selected line have a new one, **Origin**:
- A price point: the candle it formed on (for a session high, the minute of the high).
- A zone line: where its zone starts.
- A Fib level: the drawing's first anchor (the earlier of its two).

The chart scrolls that point to its middle and switches auto scroll off, so it stays there; MetaTrader's auto scroll button turns it back on. The status line says the time.

**Files:** the settings formats are unchanged. 1.71.02 reads what 1.71.03 saves, except price point settings with a row of type Candle that draws more than its open: those fall back to the backup or the defaults.

## 1.71.02

The toolbar shows 1.71.02; the indicator's properties in MetaTrader show 1.71, as for 1.71.01.

**Price points: taken lines kept until the look back drops them, or cast forward.** Parameters, **Taken lines run to**, has two new choices:
- **Look back:** a taken line or zone stays on the chart, to the right edge, drawn as taken (faint, or as Taken levels is set), until its day leaves the look back. The look back drops a day at the end of a trading day (17:00 New York): with 2 days back, Tuesday's levels go at Wednesday 17:00. Weekly and monthly levels go when their week or month leaves Weeks or Months back.
- **Cast forward:** a taken line or zone runs on to the end of the trading day a number of trading days after the one it was taken in: 1 to 60 (5 to start with), set with - and + on the row below. Weekends don't count, as in Zones. Taken on Tuesday with 2 days: to Thursday 17:00 New York.
- A row's own **Ends** (the table's Ends column) offers both too: **Cast** (the days set in Parameters) and **Look back**.
- The hover info of a taken line says where it runs to, for example "Runs: Cast forward 2 trading days (to Thu 17:00 New York)" or "Runs: Until its day leaves the look back".
- Taken levels set to Hide stay hidden.

**Zones: lines kept until the look back drops them.** A zone's ... options offer **Look back** for its high, low and 50% lines, and for its opening price line. The lines run to the right edge until the zone's day leaves Days back, at the end of a trading day (17:00 New York).
- Once price has taken the high, the low or the 50% line, its part past the zone is drawn faint, as taken price points are (at full strength while selected). Its hover info says when it was taken.
- The options popup is wider, for the sixth choice.

**Zones: takes looked for over a zone's whole life.** Up to 1.71.01, where price took a zone's lines was looked for in the week after the zone only: a line set to Until taken that price took later kept running. Now it ends at its take however long after.
- The first week and the last day are read minute by minute; the time in between by the hour, refined to the minute for an hour that took a line (to five minutes where the terminal has no minute candles that far back, to the hour where it has neither).
- A take in the minute still forming is no longer missed.

**Files:**
- **Price point settings and presets** are schema 5, which adds the cast forward days. 1.71.02 reads the older files (with 5 days); 1.71.01 and older can't read these: they fall back to their backup or their defaults.
- **Zone settings and presets** are still schema 3. 1.71.01 reads them, unless a zone uses Look back: then it falls back to its backup or its defaults.

## 1.71.01

The toolbar shows 1.71.01. MetaTrader's own version field takes two numbers only, so the indicator's properties in MetaTrader show 1.71.

**Zone lines: where they end.** A zone's ... options (Zones window) set how far its lines run past the zone:
- **High, low and 50% lines run:** Zone only, Until taken, End of day, End of week or Cast forward. Until taken (1.71: "Extend high/low until taken") now covers the 50% line too: it counts as taken once price has left it and comes back to it.
- **Opening price line:** Off, To zone end, End of day, End of week or Cast forward.
- **Cast forward** runs the lines a number of trading days past the zone's own trading day: 1 to 60 (5 to start with), set with - and + below. Weekends don't count.
- A day ends at 17:00 New York, a week on Friday at 17:00 New York. Cast forward ends at 17:00 New York on its last day.
- An end the chart can't place yet (beyond its last candle) is drawn to the right edge.
- The hover info of a line past its zone says where it runs to, for example "Runs: Cast forward 2 trading days (to Wed 17:00 New York)".

**Hover: zones no longer hide what is inside them.** With the ORG on, its zone used to cover the candles inside it, so their OHLC couldn't be read. The hover info now looks for:
1. a line: a Fib level, a price point line or the edge of its zone, or a zone line;
2. else the candle under the pointer, with a line naming the price point zones it is in ("In: ORG");
3. else the inside of a price point zone (a gap, FPFVG or FPOB).

Lines drawn exactly on top of each other are listed together, up to four, each once: Fib levels, price points and zone lines alike. Lines a pixel apart are not.

**Risk tool: numbers on the lines.** The entry, stop and targets are lines with their numbers written on them, without the coloured boxes:
- The entry is blue (dashed while it follows the market), the stop red, the targets green.
- For a long, the numbers of the entry and the stop sit below their lines and those of the targets above theirs. For a short, the other way round.
- When lines are closer than a line of text, their numbers move apart, so each stays readable.
- The loss and profit areas are no longer shaded. **Shade the risk and reward areas**, in the Risk window, brings the shading back.

**Ray, hide and row for zone lines and Fib levels.** The buttons of a selected price point now work on these lines too. What they change applies to this chart only.
- **Zone lines** (high, low, 50% and opening price, also past the zone): click one to select it.
  - **◀ Ray** rays it back to the chart's first candle. **Ray ▶** rays it forward to the right edge.
  - **Hide** hides it. The zone's ... options show how many of its lines are hidden on this chart, with **Show them again**.
  - **Row...** opens its zone in the Zones window.
  - Drag the square at its right end to extend it (Esc puts it back). **Reset end** undoes that. A ray forward replaces a dragged end, and the other way round.
  - Stored in a new file next to the chart's drawings (`.zln`), by zone and trading day, so it survives a rebuild of the zones.
- **Fib levels:** click a level of a drawing; the drawing is selected as before, and that level with it. It is drawn a little bolder.
  - **◀ Ray** and **Ray ▶** ray that one level left or right, or stop one level of a rayed drawing. Its label follows it. Stored next to the drawings (`.lvl`).
  - **Hide** switches the level off in the drawing (Properties, Fibo levels switches it on again).
  - **Edit...** opens the drawing's properties at its levels.

**Price points: taken by which candles.** Parameters has a new row, **Taken by price of**:
- **Any session:** any candle that trades through a level takes it, as before.
- **Its own session:** only candles of the session a level formed in take it: later in that session, or the same session on following days. A session row's levels belong to that session. Any other level belongs to the session open when it formed (if several are open, the one that opened last), else the next one to open.
- **Only:** only candles of the sessions switched on beside it (AS, LN, NY) take levels. With none switched on, every candle counts.
- The sessions are the range high/low rows of the Sessions group (Asia, London and New York to start with). A candle counts when it overlaps the session: minute candles exactly, older hours refined to the minute.
- Changing the rule works out every level's take again.

**Price points: tabs of your own.** On the Price points tab of the window, **+ Tab** adds a tab of your own, up to four.
- Name it in the box beside it. **Add** puts new rows in it, and a row's ... options move rows between tabs.
- **Delete tab** removes it once it is empty.
- Your tabs also appear in Parameters (switched on or off) and Visualization (their timeframes). They start on every timeframe.

**Price points: a single time.** A range high/low row given the same start and end, for example 10:00 to 10:00, draws the opening price of that minute: the row becomes an Open row, and the status line says so.
- Open rows show an end, the same as their start.
- Typing a different end makes the row a range again. A row you made a single time gets its parts back (unless the indicator was restarted in between); any other draws its high and low.

**Files:**
- **Zone settings and presets** are schema 3, which adds where the lines end, the cast forward days and an identity for each zone. 1.71.01 reads the older files: zones that extended until taken keep doing so.
- **Price point settings and presets** are schema 4, which adds the Taken by rule, the sessions that count and your tabs. Older files read as Any session.
- **Risk settings** are schema 2, which adds the shading switch. Older files read with shading off.
- 1.71 and older can't read these files: they fall back to their backup or their defaults, and report such a preset as invalid. Imported into 1.70 or 1.71, a shared settings file from 1.71.01 brings the drawing style and the drawing presets; the other parts are reported as not imported and kept as they were.
- The `.zln` and `.lvl` files are new; older versions ignore them. A Fib level hidden with Hide is switched off in the drawing, so older versions show it switched off too.

## 1.71

**Fix: the Share popup closed as soon as it opened.** Clicking **Share** showed the popup for a moment, then it was gone.
- **Cause:** opening the popup also asked for the toolbar to be rebuilt. The tool runs such a rebuild shortly after a click (32 ms later, so clicks still queued in MetaTrader reach the right buttons), and a rebuild closes any open popup.
- **Fix:** the popup opens with no rebuild pending. After an import, the toolbar is rebuilt at once, so the popup and its message stay up.

**Also in the Share popup:**
- It opens below the status line, which used to be drawn over its title row whenever a message showed.
- The folder box is an ordinary edit box, so the path can be selected and copied with Ctrl+C. Anything typed into it is put back.

## 1.70

**Share settings with other terminals.** Each account (trade server and login) keeps its own settings, so another terminal or another account used to start from the defaults. A new **Share** button on the toolbar copies them across:
- **Export** writes one file, `FibonacciPro.settings`, to MetaTrader's Common folder (`...\MetaQuotes\Terminal\Common\Files\FibonacciPro`). Every MetaTrader 5 on the computer can open it. The previous file is kept as `.bak`.
- **Import**, in another terminal or account, takes the file's settings. Choose what to take: **Styles & presets**, **Zones**, **Price points** and **Risk**. Import asks for a second click before it replaces anything.
- **Another computer:** copy the file into the same folder there. The popup shows the folder's full path in a box you can copy from.

**What's in the file:**
- The last-used drawing style.
- Zone, price point and risk settings.
- Every preset: drawing presets (including the typed styles such as FVG or OB), zone presets and price point presets.

**What isn't:**
- Drawings: they belong to a chart and its symbol.
- Price points rayed, hidden or extended on a chart, and the toolbar position.
- The lot-size calibration: it is measured per broker server, so run the script once in each terminal.
- The indicator's inputs (shortcuts, timeframe colours and so on): save those with MetaTrader's own **Save** button in the indicator's Inputs tab, or in a chart template.

**Import is careful:**
- **Broker clock:** the account keeps its own broker clock (Zones) by default, because brokers' server times differ. Switch off **Keep this account's broker clock** to take the file's.
- **Checked first:** each part is read with the same checks the tool uses for its own files. A part that can't be read (damaged, or from a newer version) or saved is reported and left as it was; the rest is imported. A damaged file imports nothing.
- **Backups:** replaced settings files and same-named presets are kept as `.bak`. Other presets stay.
- **At once:** imported settings apply immediately; nothing needs a restart.

**Start-up hint:** on an account with nothing saved yet, when the computer has a shared file, the tool says so at start-up: "Settings from another terminal are ready: Share, then Import, to use them here."

**Windows:** Share opens only while the Properties, Zones, Risk and Price points windows are closed, so unsaved edits can't overwrite an import.

## 1.69

**Ray forward.** A selected price point now has two ray buttons:
- **◀ Ray** rays it back to the chart's first candle (the 1.68 **Ray back**).
- **Ray ▶** rays it forward to the right edge of the chart.

A line rayed forward runs to the right edge even after price takes it. It keeps its taken look (dimmed), and stays drawn when taken levels are set to hide. Both rays apply to this chart only; click the button again to undo.

**Drag a price point's end.** When a level is selected, a small square (the grip) appears at its right end. Drag the grip right to extend the line, or left to shorten it.
- It can't go before the candle the level starts from.
- Esc while dragging puts it back. A click without moving changes nothing.
- A dragged end replaces Ray ▶, and Ray ▶ replaces a dragged end.
- Once an end was dragged, the buttons add **Reset end**, which undoes it.
- It is stored for this chart only, like a ray, and kept when the levels are rebuilt (a new day, a settings change, another timeframe).
- The hover info shows it: "Extended by hand to Tue 15:00 New York".

**The buttons act on the line you clicked.** In 1.67 and 1.68, Ray back and Hide acted on every line of that row's day (its high and its low together). Now **◀ Ray**, **Ray ▶**, **Hide** and the dragged end act on the one line you selected:
- A gap, FPFVG or FPOB acts as one: its zone and all its lines together.
- A session's range box (when its row draws it) is a part of its own, separate from its high and low lines: click its left or right side to select it.
- Rays and hides saved by 1.67 or 1.68 still apply, to the whole day as before.
- **Show them again**, in a row's ... options, shows its hidden lines and keeps their rays and ends.

**Session names AS, LN and NY.** On the chart, the Asia, London and New York rows are named AS, LN and NY: their lines are ASH/ASL, LNH/LNL (1.68: LSH/LSL) and NYH/NYL, and labels and hover info read "LN CE", "NY 25%" and so on.
- The table keeps the full names.
- Any row can have its own name on the chart: in its ... options, **On the chart** (up to 16 characters). Left empty, the chart uses the row's name.
- Settings saved by 1.67 or 1.68 take the short names for the three session rows that still have their default names; London's LSH and LSL become LNH and LNL. Names you changed are kept.

**Zones look back up to 120 days** (was 60): Zones window → **Days back**. As in price points, older days read M5 candles where the terminal's M1 history ends (MT5's "Max bars in chart"), both for a zone's range and for where price took it.

**Files:**
- **Price point settings** are schema 3, which adds the name on the chart. 1.69 reads the files 1.67 and 1.68 saved. 1.67 and 1.68 can't read the ones 1.69 saves; they fall back to their backup or their defaults.
- **Rays, hides and ends on a chart** are stored per line, with the dragged end. 1.69 reads the file 1.67 and 1.68 wrote. 1.67 and 1.68 can't read the one 1.69 writes, so on that chart they draw every level as its row is set. If you then ray or hide a level in them, they rewrite the file in their own layout, replacing what 1.69 stored; 1.69 reads that file (as whole days).
- **Zone settings and presets** with more than 60 days back can't be read by 1.68 or older: the settings fall back to their backup or their defaults, and such a preset is reported as invalid. With 60 or fewer, the files are the same as before.

## 1.68

**Ray back reaches the chart's history.** A rayed price point now runs back to the oldest candle the chart has on its timeframe.
- It stays drawn when you scroll back before the candle it formed on.
- In 1.67 it stopped at the left edge of the view, and disappeared once the view was before that candle.

**Taken lines can run to the end of their day or week.** In Parameters, **Taken lines run to** offers three choices:
- **The take** (as in 1.67).
- **The end of that day:** 17:00 New York of the trading day it was taken in.
- **The end of that week:** Friday 17:00 New York.

The choice applies to lines and zones. A taken level keeps its taken look (dimmed, hidden or kept). Per row, **Ends** now offers: as set in Parameters, at the take, the end of that day, the end of that week, or run on.

**Quadrants and octants.** The Parts column has two new switches for every row with a range: sessions, pre-sessions, opening ranges, gaps, FPFVG/FPOB, and day, week and month.
- **1/4** draws the 25% and 75% levels.
- **1/8** draws the 12.5%, 37.5%, 62.5% and 87.5% levels.
- **The range:** from its low to its high. For a gap, its close and open; for a zone, its bottom and top. The CE keeps its own switch.
- **Look:** dotted. Quadrants are a little lighter than the other lines, octants lighter still.
- **Labels** show just the share ("25%"); the hover info names the row ("London 25%").
- **Taken:** like the CE, each ends where price reaches it, and can alert when the row shows it.

**Bold labels.** Visualization → **Bold labels** sets every row's labels in bold. A row's ... options can set its own labels bold or regular instead.

**Look back up to 120 trading days** (was 60).
- Many terminals keep only about 70 trading days of M1 candles (MT5's "Max bars in chart" setting).
- Where M1 candles are missing, windows, opens, gaps and the minute refinement of day, week and month levels read M5 candles instead. Those older days still draw, anchored to the 5-minute candle rather than the minute.
- FPFVG and FPOB need M1 candles, so they don't appear on those older days.

**Window:** the Price points window is wider (700 px) to fit the new switches.

**Files:** the price point settings file stores the new settings (schema 2). 1.68 reads the files 1.67 saved, but 1.67 can't read the ones 1.68 saves; it falls back to its backup or its defaults.

## 1.67

**Price points.** The ICT price points, drawn for every day, week or month of a look-back, in their own window: **Points** on the toolbar, and Ctrl+Shift+L (input `InpPointsHotkey`) shows or hides them. All 55 levels are in 30 rows, plus NWOG:

| Group | Rows | Lines |
|---|---|---|
| Gaps | ORG, NDOG, NWOG | open, close, CE, and the gap as a zone |
| Pre-sessions | MN, LN and NY pre-sessions, London Close, NY Lunch | high, low |
| Opening ranges | Midnight open; the MN, LN, NY AM, LC and NY PM opening ranges | open; high, low |
| FPFVG & FPOB | The first M1 FVG and order block of the MN, LN, NY AM, LC and NY PM windows | the zone and its CE |
| Sessions | Asia, London, New York | high, low |
| OHLC | Day, week, month | high, low (open, close and CE as options) |

At first only the Asia, London and New York highs and lows, and NDOG, are switched on.

**How they anchor:**
- **Clock:** times are New York times, converted with the broker clock set in the Zones window, so daylight-saving weeks stay right.
- **To the minute:** each high and low starts at the M1 candle that made it, even on an H1 or H4 chart.
- **Trading days:** a trading day runs from 17:00 to 17:00 New York. The look-back counts trading days (Monday to Friday), not calendar days.
- **Window ends:** a window ends before its end minute (09:30 - 10:00 reads the 09:30 to 09:59 candles).
- **ORG and NDOG:** the ORG close is the regular session's close of the session day before; a holiday is skipped. Monday has no NDOG, because its gap is the NWOG.
- **Week opens with** (Parameters) sets NWOG and the weekly open, and is your choice:
  - the first candle after the weekend: the Sunday candle if your broker has one, otherwise Monday's (the default);
  - always Monday's first candle.
- **FPFVG:** the FVG's middle candle opens inside the window.
- **FPOB:** the last opposite candle before the first close beyond a swing that formed in the window (or within 10 minutes after it).
- **Day, week and month levels** come from H1 candles, refined to the minute.

**Lines end where price takes them** (Parameters, on by default):
- **Highs and lows:** a high ends at the first candle trading above it, a low below it.
- **Opens, closes and CEs** end when price comes back to them after leaving them.
- **Zones:** a gap, FVG or order block ends when it is filled, that is when price reaches its far edge. Its CE and near edge end where price reaches them.
- **Taken levels** are dimmed (the default), hidden, or kept as drawn.
- **Off:** every line runs to the right edge.
- **Per row:** **Ends** follows Parameters, or always ends where taken, or always runs on.
- **Alerts** are set per row: a sound and/or a push notification when price takes one of its levels, once per level across every chart of the workspace.

**On the chart:**
- **Style by role:** opens dashed, closes solid, highs dash-dot-dot, lows dash-dot and CEs dotted; the edges of gaps and zones are solid.
- **Colours** follow the Zones window's session colours.
- **Labels** sit at the line ends, stacked so they never overlap. Names at the same price merge into one label ("LSH / NYH").
  - A label shows the name, the name and day, or the name and price, for every row or per row.
- **Zones** are shaded behind the candles (order blocks lighter, FVGs darker) and blend with Fib and session shading.
- **Off-screen levels:** arrows at the top or bottom edge show untaken levels above or below the visible prices.
- **Pinned names** (an option): a line that starts off screen also shows its name at the left edge.
- **Hover info:** the name, price, when it formed, and whether and when it was taken. For zones: the top, bottom, CE and size.

**Select one** by clicking it. Three buttons appear:
- **Ray back:** extends it to the left edge of the chart.
- **Hide:** hides it.
- **Row:** opens its row in the window.

Ray back and Hide apply to this chart only and are remembered. Esc or a click elsewhere deselects it. A row can ray back by default, and its ... options show hidden levels again.

**The window,** laid out like the Zones window:
- **Parameters:** groups, look-back (days, weeks, months), lines end where taken, week open, alerts.
- **Visualization:** the highest timeframe for each group, labels, label size, merged labels, pinned names, arrows, hover info.
- **Fill:** zone shading, opacity (with a slider), OB and FVG shades, range boxes.
- **Price points:** a table with a filter for each group.
  - Click **Name** or **Start / End** to sort; click again to reverse.
  - Each row sets on/off, name, times, parts (O, H, L, C, CE, Box), style (by role, or one style), width, colour, label and ends.
  - Its ... options set the group, the type (range, open, FVG, order block), line names, Mondays only, ray back, the alert, and show hidden levels again.
- **Presets:** save and load, with two built in (ICT price points, All off).
- **Shared:** settings are shared by every chart of the workspace.

**Fib drawings are numbered** per timeframe and type: "H1 FVG 1 ▲", "H1 FVG 2 ▼", "H1 KH 3".
- Both directions share one count, and each timeframe counts separately.
- The next number is one more than the highest in use.
- Existing names are left alone. A 1.66 name without a number counts as 1.
- A duplicate of a typed drawing gets the next number.

**Toolbar:** the title is now ":: Fibonacci Pro 1.67" (drag it to move the toolbar), to make room for the Points button.

**Files:**
- **Price point settings:** `FibonacciPro\<server>_<login>_<workspace>.points`.
- **Levels hidden or rayed back on a chart:** next to that chart's drawings, in `<drawings file>.pts`.
- **Presets:** `FibonacciPro\Presets\*.fpt`.
- **Everything else** is unchanged, and 1.66 ignores the new files.

## 1.66

**Lot size from your risk.** Press on the chart, drag to your stop and release. The box shows the volume whose loss at the stop matches your risk per trade, commission included.

**Making a measurement:**
- Click **Risk** on the toolbar, or press Ctrl+Shift+R (input `InpRiskHotkey`). Until you've saved risk settings, the first measurement of a session opens the Risk window so you can check your risk per trade.
- **Market entry** (the default): press anywhere, drag to your stop and release.
  - The entry is the live ask for a buy and the bid for a sell. It moves with every tick, so the size stays right until you place the order.
  - A stop below the bid makes it a buy; a stop above the ask makes it a sell.
- **A price you choose** (limit or stop order): press at your entry, drag to your stop and release. Or click the entry, then click the stop.
  - The tag names the order to place: BUY LIMIT, BUY STOP, SELL LIMIT or SELL STOP.
- **Market / Limit** on the risk bar under the toolbar switches between the two. The choice is remembered.
- **No magnet:** the stop and entry stay where you put them, rounded only to the symbol's tick size.

**On the chart:**
- **Lines:** a grey entry line (dashed while it follows the market), a red stop line and green target lines, with red and green areas behind the candles.
- **Price tags** at the right edge, for example:
  - "BUY 0.47 lots at market 1.10010"
  - "SL 1.09800  -21.0 pips  -98.70 USD (0.99%)"
  - "TP1  2R  1.10430  +42.0 pips  +197.40 USD"
- **Distances** are in pips on forex, and a price difference elsewhere.
- **Before you press,** the crosshair already shows the size for a stop at the pointer.

**Adjusting:**
- Drag the stop, a target or (for a price you choose) the entry. A plain click moves nothing.
- Targets set as an R multiple follow the stop; a dragged target keeps its price.
- Double-click a target line to remove it.

**Targets:**
- New measurements start with the targets set in the Risk window (2R by default; "1 2 3" gives three).
- **+TP** on the risk bar adds targets at the R multiples typed next to it: one (3) or several (1.5 3 5).
- **-TP** removes the farthest target. A measurement holds up to 8 targets.

**One-off:** the measurement isn't saved. Esc, × on the risk bar or a new measurement removes it.

**Risk window** (the "Risk ..." button on the risk bar):
- **Risk per trade:** a fixed amount, % of balance, % of equity, or % of a fixed base (for example a prop firm's starting balance).
- **Commission per lot,** round turn, set per symbol. It adds to the loss at the stop and comes off target profits.
- **Defaults:** the entry type and the starting targets.
- **Value of 1.00 lot** on the chart's symbol, from each method below, with a field for your own value.
- **Saving:** settings are saved per trading account and shared by every chart and workspace of that account.
- **Preview:** while the window is open, the box on the chart shows its settings before you press OK.

**The value of a lot.** Index CFDs differ between brokers (US100 can be 1, 10 or 20 USD per point per lot), and some brokers publish a wrong tick value. The tool takes the value from, in order:
1. **Your own value** for the symbol, from your broker's contract specification. It's typed per pip on forex and per 1.0 move elsewhere.
2. **The calibration** from the new script, `Fibonacci_Pro_Calibrate.mq5` (below).
3. **The contract size checked against the tick value.**
   - When the two agree within 2%, the larger is used, so the volume errs small.
   - When they disagree, there is no size. The Risk window shows both, with buttons to use either one, and suggests calibrating.

**Volume rules:**
- Lots are always rounded down to the volume step.
- Below the minimum volume, the tag says so and shows what the minimum would lose.
- Above the maximum volume, the size is capped.

**Calibration script** (`Fibonacci_Pro_Calibrate.mq5`, installed in `MQL5/Scripts`). MT5 doesn't let indicators call its profit calculation, but scripts can. Drop the script on any chart:
- **What it measures:** for every Market Watch symbol (or only the chart's symbol, an input), how much 1.00 lot gains or loses over a price move. It uses the same calculation the terminal uses for your positions.
- **Where it saves:** one file per trade server, which every chart picks up within seconds.
  - Values for symbols no longer in Market Watch are kept.
  - A readable copy (`.csv`) is written next to it.
- **What it reports:** each symbol in the Experts log, with whether the contract size and tick value agree, and a summary of the symbols where they don't.
- **Two sources outvote one:** if the contract size and the tick value agree with each other but not with the terminal's calculation, the symbol isn't calibrated (and an older calibration of it is dropped), so the tool uses the two that agree.
- **No orders:** it sends none. Run it again if your broker changes contract sizes; a changed contract size voids the old value.

**Currency conversion.** When the symbol's profit currency differs from the account currency, the value is converted at the current rate of a symbol that quotes the two. That symbol is looked for in Market Watch, then in the full symbol list; one found only in the full list is added to Market Watch, because MT5 only streams quotes for Market Watch symbols.

**Files.**
- **Risk settings:** `FibonacciPro\<server>_<login>.risk`.
- **Calibration:** `FibonacciPro\<server>.calib`, plus the readable `.calib.csv`.
- **Everything else:** drawings, presets and zone settings are unchanged.

## 1.65

**Drawings are typed automatically.** When you release the mouse, the tool reads the candles under the two anchors and recognises what you drew:

| You draw | Type |
|---|---|
| One click on a high, or on a low | KH (key high), KL (key low) |
| One candle, from the high to the top of the body | PW (premium wick) |
| One candle, from the low to the bottom of the body | DW (discount wick) |
| One candle, high to low; a wick tip to the far side of the body; or open to close | OB (order block) |
| Neighbouring candles, body edge to body edge, with the bodies apart | VI (volume imbalance) |
| Candle 1 to candle 3 across a fair value gap | FVG |
| The same, extended to take in one volume imbalance beside the middle candle | UFVG |
| From the far edge of the volume imbalance below the middle candle to the far edge of the one above it | SPB (no FVG needed) |
| A low and a high on different candles, the low below the high | KR (key range) |

- **Style:** each drawing gets its type's style, its timeframe's colour and width, and a name such as "H4 FVG ▲" (▲ bullish, ▼ bearish).
- **Your edits stay:** detection runs once, when the drawing is created, so renaming or restyling later is never overridden.
- **Snapping:** anchors must snap to candle prices (`InpSnapOHLC`). A drawing that matches no type gets the KR style and is named "H4 Fib" (or "H4 Line" for a single click).

**Colour shows the timeframe.** The eight colours were chosen by measurement for dark charts:
- Every pair is clearly different, including for red-green colour-blind viewers.
- None is close to green or red candles or to the default zone colours.
- White is left free for OTE lines.

| Timeframe | Colour | Width |
|---|---|---|
| MN | Pink #FF66B8 | 2 |
| W1 | Yellow #FFFF19 | 2 |
| D1 | Cyan #19FFFF | 2 |
| H4 (also H6, H8, H12) | Orange #FF8800 | 1 |
| H1 (also H2, H3) | Periwinkle #8C8CFF | 1 |
| M15 (also M20, M30) | Sand #E6C37E | 1 |
| M5 (also M6, M10, M12) | Sky blue #66CCFF | 1 |
| M1 (also M2, M3, M4) | Grey #8C8C8C | 1 |

The colours and the two widths are inputs (`InpColorMN` to `InpColorM1`, `InpWidthHigh`, `InpWidthLow`).

**Levels.** Every drawing starts unfilled, with twelve levels: 0, 12.5, 25, 37.5, 50, 62, 62.5, 70.5, 75, 79, 87.5 and 100.
- **Boundaries:** dashed for gaps (FVG, VI, UFVG, SPB, PW, DW), solid for OB and KR.
- **Inner levels:** quadrants (25, 75) are dash-dot, octants (12.5, 37.5, 62.5, 87.5) dash-dot-dot, and the CE (50) dotted.
- **OTE (62, 70.5, 79):** white, thin and solid, each labelled with its number.
- **On by default:** boundaries, quadrants and the CE. Octants and OTE are in the list but off.
- **Name tag:** the drawing's name sits above its upper boundary. In label text, `%n` now shows the drawing's name.

**Fibo levels tab:**
- A ≡ handle at the end of each row: drag it up or down to move that level.
- Sort: the first click sorts low to high, the next high to low.
- An "All" width button under the Width column, like the "All" colour button.
- One-click switches for Quadrants, Octants and OTE.
- Defaults restores the type's own level set.

**Used.** A "Used (stop extending)" checkbox on the Common tab, and a Used column in the drawings list:
- **Ticking it** stops the drawing at the first candle that traded into it and fades it. A key range stops at the latest candle.
- **Unticking it** makes the drawing extend again.
- **Adjusting:** you can still drag its end to a different candle.

**Built-in presets.** FVG, VI, UFVG, SPB, OB, PW, DW, KH, KL, KR and "KR + OTE" are installed on first run:
- They're ordinary presets, so you can edit, re-save or delete them. "Restore built-ins" in the Load dialog (click twice) writes them again.
- A preset named after a type is the style new drawings of that type get. Style an FVG the way you like, then save it as "FVG".
- A preset saved from a drawing in its timeframe colour stays coloured by timeframe when loaded onto other drawings.

**Drawings list:** the Type column shows the detected type, and a Used column has the switch. The list is 28 px wider.

**Compatibility.** The type, direction and used state are stored in spare bits of the drawings file:
- Every earlier version still opens drawings saved by 1.65. Used drawings show stopped but not faded, and the name tag shows as `%n`.

## 1.64

**Killzones stay visible over Fib ranges.** Up to 1.63, each shaded Fib range was painted over everything beneath it. Zone shading disappeared wherever a Fib range was shaded, and overlapping Fib ranges erased each other where they overlapped.

**All shading blends.** Fib fills and zone fills are now combined in one pass, so every shaded area stays visible where it overlaps another:
- Ranges drawn on higher timeframes go underneath, then ranges drawn on lower timeframes. Among Fibs drawn on the same timeframe, the selected one is on top.
- Zone shading goes on top, so killzones keep their own colour.
- Fib fills with a vertical gradient look the same as before.

**Two new settings on the Zones window's Fill tab:**
- **Zones cut through Fib shading:** Off, Half (the default) or Clear. Inside each shaded zone, Fib shading is reduced by that much, so killzones show as clear coloured windows even through heavy range shading. Fib levels and labels aren't affected.
- **Fib shading on lower timeframes:** Full (the default), Faint or Off. On charts below the timeframe a Fib was drawn on, its shading is drawn as set, at a third of its opacity, or not at all. The Fib's levels and labels stay as they are.

Like the other zone settings, both are shared by all charts of the workspace. Loading a zone preset keeps them, as it keeps the broker-time setting.

**Settings compatibility.** The two settings are stored in spare bits of the zone settings file, which keeps the 1.63 format:
- 1.63 can read zone settings and presets saved by 1.64; it ignores the two new settings.
- Settings from 1.63 open in 1.64 with Half and Full.

**Speed.** All shading still goes into the one background image, so there is no extra image upload per frame. Gradients are drawn in steps too small to see, which keeps redraws quick even with many shaded ranges on screen.

## 1.63

**Every zone has its own marker strip.** Overlapping zones no longer share one engulfing rectangle.
- **Automatic separation:** overlapping strips separate automatically. The longest zone sits nearest its position (the low, the high, or the chart edge), and the others step away from it one row at a time. Strips that only touch still share a row.
- **Stack**, a new option in each zone's Marker popup:
  - **Auto** (the default) moves the strip clear of other strips.
  - **Fixed** keeps the strip exactly at its distance, even on top of another strip. Where strips overlap, their colours are blended.
- **Distance** now applies to all four positions. It is measured from the zone's low, from its high, or from the chart's bottom or top edge. Strips at the chart edge start at 0, flush with the edge, as in 1.62.
- **Drag to place:** while the Zones window is open, press a marker strip on the chart and drag it up or down. The strip follows the pointer.
  - When you release it, its zone switches to Fixed at that distance, so the strip moves the same way on every day.
  - Esc during the drag puts it back.
  - Apply or OK keeps the change; Cancel reverts it.

**Tooltips on zone lines.** Pointing at a line, within 3 px of it, shows what the line is and its price:
- **50% line (midline):** its price, plus the range high and low.
- **Extended high and low:** the price and whether price has taken it out, for example "Taken 03:00 New York" or "Not taken yet". The tooltip works along the whole extension, up to the time it was taken or to the chart's right edge.
- **Range box high and low**, and the **opening-price line**.

Each line tooltip also shows the zone's name, group, date and New York times. Marker strips keep the full zone tooltip. While the Zones window is open, it adds "Drag up or down to place this marker".

**The 50% line has its own switch** in the "..." options, separate from the range box. Settings from 1.62 look the same as before: a zone that had the range box gets both.

**Settings format.** Zone settings and zone presets are saved in a new format (version 2).
- 1.63 reads 1.62's zone settings and presets.
- 1.62 can't read zone settings saved by 1.63. It falls back to the backup file while that is still in 1.62's format, otherwise to its default zones. It doesn't overwrite the 1.63 file unless you press Apply or OK in its Zones window.
- 1.62 can't load zone presets saved by 1.63. The two built-in presets work in both versions.

## 1.62

**Sessions, killzones & macros.** A new **Zones** button, left of the × on the toolbar's title row, opens a window styled like Properties. All times are New York time, with daylight saving handled automatically.

The window has four tabs:
- **Macros:** the zone table. Filter it by group: All, Sessions, Killzones, Silver Bullet, Macros or Time lines. Each row has:
  - On/off, Name, Start and End;
  - boundary-line style (or None), width and colour;
  - Label: Off, Name, or Name + times;
  - Marker, which opens a popup with:
    - position: below the low, above the high, chart bottom or chart top;
    - alignment: centre or right;
    - distance and height in pixels;
    - opacity;
  - a "..." button with more options:
    - group;
    - fill this zone;
    - range box with a 50% line;
    - extend the high and low until price takes them out;
    - opening-price line, to the zone end or the end of the day;
    - alert when the zone starts.

  Start = End draws a single time line, and End before Start runs past midnight. The tab also has Add, Defaults, Sort by time and paging.
- **Parameters:**
  - master switch;
  - group toggles;
  - trading days (a day ends at 17:00 New York, so Sunday evening's Asian session belongs to Monday);
  - days back and today's upcoming zones;
  - broker clock: Auto-detect, NY + 7 h, or GMT+N with no DST, EU DST or US DST, with a live "New York = server" check line;
  - alerts: sound and push to phone, minutes before, and a Test button.
- **Visualization:**
  - the highest timeframe each group is drawn on;
  - boundary lines full height or zone range only;
  - label size;
  - hide labels that don't fit, highlight the live zone, fade older days, hover info.
- **Fill:**
  - on/off;
  - full height, range box, or both;
  - vertical gradient;
  - opacity slider.

**Overlaps stack in an engulfing manner** (replaced in 1.63 by a separate strip per zone):
- An outer zone's marker keeps its own name row on the outer side and wraps the markers of the zones inside it. For example, London wraps London AM and London PM, and New York wraps New York AM and PM.
- Zones that only partly overlap stack in separate rows.
- Zones that just touch share a row.
- Overlapping fills and strips are blended, not overwritten, so nested zones darken naturally.

**Defaults:**
- The seven sessions: Asian 19:00-04:00, London 03:00-12:00, New York 08:00-17:00, London AM 03:00-07:00, London PM 07:00-12:00, New York AM 08:00-12:00, New York PM 12:00-17:00.
- The killzones, Silver Bullet windows, macros and time lines from the lecture. In total the list has 33 zones.

**Highs and lows** come from M1 data, so a 20-minute macro is exact even on an H1 chart.

**Other features:**
- **Presets:** save, load and delete named zone presets. ICT Forex and ICT Indices are built in. Loading a preset keeps your broker-time setting.
- **Shared settings:** they apply to every chart using the same workspace name. Changes made on one chart reach the others within a couple of seconds.
- **Zones button:** it takes the colour of the live zone. Its tooltip shows the New York time, the live zone with the time left, and the next zone with a countdown.
- **Hover tooltip:** pointing at a zone's marker or line shows its name, group, date, New York and server times, high, low, range, open and status.
- **Alerts:** sound and/or push notification when a zone starts. Each alert fires once per zone and day, even with the indicator on several charts.
- **Hotkey:** `InpZonesHotkey` (Ctrl+Shift+K) shows or hides all zones.

## 1.61

Built on 1.60, which draws on a canvas. 1.70's chart-anchored native objects are not included.

**Drawings list**, opened from the new List button on the toolbar. It is the same panel as in 1.70:
- Search by name or description.
- Filter by All, This TF, Fibs or Lines.
- Sort by #, Name, Type, TF or Price; click a header again to reverse the order.
- Each row has a colour swatch and buttons to:
  - show or hide the drawing on this timeframe;
  - Go, which scrolls the chart to it;
  - Edit;
  - Delete, clicking twice to confirm.
- Click a row to select the drawing; double-click to open Properties.
- "Show all here" and "Hide all here" act on every drawing in the filtered list.
- Page with the < > buttons or the mouse wheel. The list follows the drawing selected on the chart.

**Drawings per workspace:** the default and the maximum are both 1000 (`InpMaximumSetups`). Drawings outside the visible time window are skipped before any projection or drawing work, so 1000 drawings mostly cost memory, not redraw time.

**Redraw interval:** the default is now 8 ms (`InpFrameMilliseconds`, range 8 to 100). With canvas rendering every redraw re-sends a full-chart bitmap. If panning makes the terminal feel heavy, set it back to 16.

**Candle tooltip:** the instrument and timeframe are on their own line under the date and time, which makes the tooltip narrower.

**Fibo levels tab:** an "All" colour button sits under the Color column. It opens the colour palette and sets every level to the chosen colour.
- The button shows the shared colour when all levels already match, and white when they differ.
- Like other edits, the change is kept only after Apply or OK.

**Other changes:**
- The toolbar title shows the version number.
- New symbols are built from code points, so they display correctly whatever encoding MetaEditor assumes.

## 1.70 (reverted)

Drew levels, labels, the diagonal and handles as native MT5 chart objects, which move with the chart without lag. Reverted at the user's request. The code is still in git history at `77f8a8d`.

## 1.60

See `README.md`. In short:
- Fixed the tool sometimes failing to attach and sometimes ignoring new draw requests.
- Removed synchronous chart-object calls.
- New features: hover tooltips, opacity slider, preset delete, label position, single-click horizontal lines, higher-timeframe visibility.

## 1.50

The original version.
