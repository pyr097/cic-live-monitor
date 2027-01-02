# Architecture

## Boundaries

Live Monitor is an isolated CFW app (`type=app`, one `app.so`, framework ABI 7) in the **Vehicle information** section. CFW runs
it in a process of its own and gives it everything it uses: the entry row, keys, LVGL screen, files, a background job and the
car. It links no library and uses no QNX header. There is no link with Android Auto.

| Part | Thread | Contains |
|---|---|---|
| `src/main.c` | app | the entry, the screen, engine session |
| `src/ui.c` | app | LVGL pages |
| `src/client.c` | app | applies the messages of the collector and sends commands |
| `src/screens.c` | app | reads and checks the screens file; no files, no LVGL |
| `src/screens_ui.h` | app | draws the pages of that file, part of `src/ui.c` |
| `src/place.c` | both | position and speed: from CFW to a message, and from it to the log |
| `src/link.c` | both | the two message queues |
| `src/collector.c` | job | profile, ECU jobs, CSV log |
| `src/transport.c`, `src/car.c` | job | read-only gate; requests to CFW's shared diagnosis service |
| `src/storage.c` | both | settings (app), CSV logs and export (job) |

## Lifecycle

- The entry opens the monitor itself. Nothing is sent to the car until it opens.
- Opening it starts the collector as a CFW job.
- While it is not in front (menu, camera, PDC, another BMW page) nothing is read, except a CSV log in progress and what the
  pop-ups need. With neither on, the collector ends after 20 s; while a log is on, it ends after 5 minutes without values.
  Opening the monitor starts it again.
- Back leaves the monitor. The entry then shows one row, **Live Monitor**, which opens it again. The screen belongs to CFW,
  which takes it away for the camera and PDC.
- If the app fails, CFW ends its process and gives the screen back. The BMW interface is not affected.

## Messages

The app thread and the collector share no data. They exchange ASCII messages under 192 bytes through two queues of 64 in
memory, one per direction (`src/link.c`). A full queue refuses the message; nobody waits.

Protocol version `N57/1`:

```text
N57/1 S <signal_id> <value_base_units> <monotonic_ms_u32> <source>
N57/1 X <signal_id>
N57/1 P <rpm> <torque> <timestamp> <source>
N57/1 T <status>
N57/1 I <identification_hex>
N57/1 PAGE <page> <needed_mask_hex64> <bank>
N57/1 CAP <available_mask_hex64> <bank> <identity>
N57/1 POS <lat_2^32> <lon_2^32>
N57/1 SPEED <km_h>
N57/1 C <id> LOG <0|1>
N57/1 C <id> EXPORT
N57/1 A <id>
```

- Both sides use the monotonic clock of CFW with u32 subtraction, so wrap-around is safe.
- `DEMO` samples are rejected in real mode and vice versa. NaN, infinity, impossible ranges, long
  fields, embedded NUL and extra fields are rejected.
- `P` carries RPM and torque from the same ECU answer. Both values are validated before the model
  changes, so estimated power is always computed from one acquisition.
- `POS` and `SPEED` go to the collector only while the CSV log is on. The log writes them while they are under 5 s old.
- A page of the user is announced as the Engine page, with the mask of its own signals.
- A value is sent when it is new, and everything again once a second, which repairs what was lost. A persistent cursor goes on where
  the queue was full.
- Commands are retried until `A` (ACK) and de-duplicated by id, so side effects such as export are not
  repeated. The visible page is re-announced periodically.

## Data model

43 signals (`enum N57Signal` in `include/n57/core.h`): 26 diesel and common values, 6 petrol values
(ignition advance, lambda bank 1 and 2, throttle, wastegate duty, low-pressure fuel), two derived
values (relative boost, estimated power), two DPF pressure drops for the CSV log only, four battery values
(voltage, current, temperature, charging target), the oil pressure, and two that only the reader uses: the friction, which it takes off the
torque of the petrol ECUs that leave it in, and the number of cylinders. Signal sets travel as 64-bit masks (`N57Mask`). Each signal has
a range and a time-to-live. A sample
is `VALID`, `MISSING` or `REJECTED`; a value older than its TTL is shown as unavailable. Relative boost
is absolute manifold pressure minus barometric pressure; estimated power derives from RPM and torque
with the same timestamp and source. History keeps 301 points (five minutes at 1 Hz) for the charts.

## What is learned about an engine

`src/learn.h` follows the values on the app side and keeps the result for each engine ECU in `engines.txt` (`N57Engine`, the last six):

- the highest power and torque that were held for three samples. `n57_top()` turns them into the end of the scale, the only source for all
  layouts and the pages of the user
- whether there was boost. The N53 and the N54 identify themselves the same, so target boost and wastegate wait for it
- whether there was oil pressure. Without any for 8 s with the engine running, the value goes until the app starts again. Once a car has shown
  some, a zero is always shown

`n57_known()` takes the values that are not there out of the mask of the reader.

## Scheduling

The collector keeps one request in flight and **reads only what is on screen**. The view sends the page and a
mask of the signals it needs (`n57_needed`): the cards of the visible page, the three chart favorites, the signals
behind any personal alert limit that is set, and the inputs of derived values (boost needs manifold and barometric
pressure, power needs RPM and torque). Settings requests nothing. A job none of whose signals is needed
is skipped. With the CSV log on, every signal is read so the log is complete. Fast values are read
every 100 ms, temperatures every second and DPF values every 5 s; due jobs run back to back. One query
has a global 2 s deadline and at most 32 frames of 512 bytes. Repeated loss forces a re-identification
before the next job.

## Rendering

The app draws on the LVGL display of CFW, which has the size of the CIC overlay (1280x480 or 800x480).

- **Refresh period**: the LVGL refresh timer runs every 33 ms (at most 30 frames per second) and widgets
  are updated at the same rate. The frame rate reached on the CIC is in the `perf:` log line.
- **Direct mode**: LVGL draws straight into the frame that CFW presents, without an intermediate buffer or copy.
- **Partial repaint**: pages are rebuilt only when their content changes (page, layout, units, language,
  ECU). A bar repaints the strip between its old end and the new one, a needle its visible part and only when it moves by a degree, and a number
  its own width. `tests/test_ui.c` compares the result with the whole page painted anew, pixel by pixel.
- **Gliding needles and bars**: needles, bars and shift lights cross to each new sample at a steady speed, in
  100 to 450 ms. When the average frame takes longer than 40 ms they jump to each sample, and glide again below 25 ms.
- **Flat fills**: panels use solid colours; captions, values and accents are plain text and rectangles.
- Every five seconds the app logs `perf: fps draw max kpx easing` to the CFW plugin log.

The Live page has seven layouts (`N57_LAYOUTS`): gauges, digital, bars, the overview, G series, Sport and G-force. Up/down on the
Live page or the Settings row switch the one of the mode in front (`layout`; `layout_other` is the one of the other mode); both are stored in `settings.ini` (version 8). `n57_drive_signals()` picks up to six
signals the engine has, for the layouts and for the reads, and `n57_overview()` the ones of the overview.

`n57_warnings()` decides what the Live tab warns of, `src/notice.h` draws it. The car of the overview is `src/car_art.h`, made by
`tools/car_art.py`: one drawing with four sets of colours (warm, cold, hot, DPF at work), and the same four for the red pages.

The colours of every page are in the two `palettes` of `src/ui.c`; `n57_red()` says which one: red in the Sport mode (`sporty`), and only there. Changing it
builds the page anew, and the dials and bars that are painted beforehand remember which colours they have.

The round dials (`src/sport.h`) and the angular scales (`src/gseries.h`) are not LVGL meters. For each pixel of a scale its place on it is
worked out once; drawing copies the picture in strips of 16 rows and lights what is behind the needle, and a needle repaints only the part of the
scale beside it. Both share one block of memory, because only one of these layouts is on the screen.

## Gearbox

While the Live tab or the Gearbox page is in front, the view sends `N57/1 GEARBOX 0`, `1` (the gear is on
the screen) or `2` (Gearbox page: also turbine and engine speed) and the collector puts requests to the gearbox unit (address `18`) between those for the engine, for at most about a third of the
time, and at once when an answer changed that decides if it is D/S. On the other tabs it sends `3`, for the mode, except on Faults and while something is measured. All of them are read-only (`src/gear.c`). `1A 80` tells the unit by its diagnosis index:

- GS19D (`0204`) and GS19B (`0202`): `21 17` lever, `21 18` position, `21 19` shift program, `21 0A` gear, `21 0B` converter, `21 01` oil, `21 16` buttons, `21 05` turbine and `21 06` engine speed.
- F series (`22 F1 50` starting with `0F 14`): `22 DA 27` lever, `22 DA 2E` gear, `22 DA 12` oil, `22 DA 2A` turbine speed, as found by the Gearbox Monitor of robfenlon.
- Any other unit is left alone, and after four requests without an answer too, until the engine is identified anew.

D/S: with GS19D the lever says so (`1F`, `20`, `21`); in D a sport program alone does not count, because the gearbox may choose one itself. With GS19B the shift program (`02`, `03`)
decides, once it was read twice. `n57_follow_gear()` changes the mode, with its layout, on every page.

## G-force

While the G-force layout is in front, the view sends `N57/1 DYNAMICS` and the collector asks the stability control (address `29`) between the requests for the
engine. All of them are read-only (`src/dyn.c`). `1A 80` tells the unit by its diagnosis index:

- `0BCx`, `0D1x`, `062x`, `002x` (DSC of Bosch): `21 02` steering, pressure and accelerations, `21 01` wheel speeds. `0620`, `0621`, `0020` and `0021` have no sensor along
  the car: the change of the wheel speeds takes its place.
- `05Bx` and `0030` (E8x, E9x, Z4 E85): `21 06` and `21 07`.
- A unit that is in neither list, or refuses the first way, is asked the other way once.
- F series: `22 DB DA`, `22 DB DB` accelerations and `22 DB D4` steering from the chassis management (address `1C`), `22 DB E4` wheel speeds and `22 DB E5` pressure from the DSC.

Lost answers never end it: after eight in a row it begins again with `1A 80`, and every third attempt asks the chassis management of the F series. What brought
nothing goes to the view as `N57/1 DYNOTE <index> <unit> <request>: <reason>`: `7F nn` refused, `--` no answer, `Enn` a reason of CFW (`CFW_CAR_*`).

The accelerations are asked about ten times a second, as far as the engine leaves time, the wheels about twice. BMW's files give places and factors.

## Tyres

While the Live tab is in front, the view sends `N57/1 TYRES` and the collector puts one request to the tyre unit (address `20`) between
those for the engine. All of them are read-only (`src/tyres.c`): `21 30` to `21 33` or `21 10` to `21 14` on the E series, `22 DC C1` to `DC C4`
(F01, F10) or `22 DC D5` to `DC D8` on the F series. BMW's files for these units give the layout of the answers; the pressures are
absolute, for the old unit of the E60 and E65 by analogy. A round takes place every 10 s. After four requests without an answer the unit is left alone until the engine is
identified anew.

## Tests

`N57Model.view_at` is the page in front of the Monitor tab: the Tests page, the acceleration times, the engine check or the pull recorder. `src/timer.c` measures the
two runs from the speed of the CIC (`CICFW_DATA_SPEED`), and only while its page is open. The times are in `times.txt` and `times-mph.txt`.

## Screens of the user

`N57Model.screens` points to the accepted file, or is NULL. Its pages are numbered from `N57_PAGES`, so the standard pages keep
their numbers and their code. Lists in the file are checked but not shown. The import parses the whole file before it replaces the
copy in `CFW_DATA`. One value per second of every signal is kept while the monitor is open, for the charts of these pages.

## Web

`web/` is a static site without a build step: the screen editor, the CSV analyzer and a home page.

- `web/wasm/` is `ui.c`, `screens.c` and `core.c` with the pinned LVGL, built with Emscripten by `tools/build_web.py`.
  `build.json` has the hash of the sources, and a test fails when they no longer match.
- The BMW CIC USB Suite shows the same editor in its own window: `editor.html?app`, with the look of the app from `web/editor/app.css`, its
  languages from `languages.js` and the messages of `host.js`. It downloads the files that `app.json` lists, which `pages.yml` writes.
- Another test draws the same pages here and in WebAssembly and compares every pixel.
- `web/editor/`: `state.js` holds the design and its undo history, `stage.js` the screen, `library.js` the values, `inspector.js`
  the properties, `dialogs.js` the engine, the gallery and the way to the car, and `designs.js` lays out the ready-made pages.
- The editor reads and writes the file in JavaScript, but only the C parser decides whether it is valid.
- The analyzer reads the files in a Worker. Its content policy allows no connection except the map tiles.

## Failure behaviour

| Event | Result |
|---|---|
| Group of values refused, or unanswered twice | Session kept; half as many values per request while this ECU answers |
| Value out of range | Only that value is discarded |
| Reply missed | Session kept; the shared service has the ECU identify itself before the next read, which discards late replies |
| Another app defined the block of values | The block is defined again, no wrong value is shown |
| Shared diagnosis service missing | No value is read; the status says that the service is not available |
| Link lost or three failed reads in a row | Session closed, ECU identified again before the next job; the last values stay until they expire |
| Preparation step of a job fails | The read is not sent |
| Screens file with an error | Nothing changes; Settings shows the line and the reason |
| Position or speed missing or not understood | Its rows are left out of the log |
| Profile unverified or identity mismatch | No engine value is read |
| App fails or stops answering | CFW ends its process and gives the screen back |

## Dependency on CFW

Generic code and its tests live in `cic-plugin-framework`. This repository pins one revision of the
public SDK in `dependencies.lock.json` and holds no submodule or patch of the framework; the shared diagnosis service in
`third_party/cfw-diag` is a pinned copy for the tests. Without a
compatible CFW the app does not open. The build reads only the public headers.

CFW provides LVGL, the screen and every service of the app. The build rejects an `app.so` that asks for a library or for a
function outside the ones CFW gives.

The app changes nothing in flash and nothing in Android Auto.
