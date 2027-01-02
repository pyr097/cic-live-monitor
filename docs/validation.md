# Validation status

The 88 E/F definitions are embedded in `app.so`. The USB ZIP has only four separate `.profile` files. The extra D71N47A0 and MSV70 variants use a `candidate-` prefix to prevent filename collisions. External telemetry overrides still require an exact identity match.

Published profiles use `verified 1`. Built-ins require a matching ECU selector. External telemetry overrides still require the exact identity. The v1 identification probe has no telemetry jobs. The app is tested in a BMW E92 330d from 2010 (N57, `D73N57B0`). Validation in cars with the other engines remains pending.


## 0.4.0 profile coverage

The host suite selects 88 profiles across 193 ECU identifiers and checks the address,
protocol and signal masks. The LVGL host test draws the Driving page of every profile in
six of its layouts at 800 and 1280 pixels. Both SH4 packages include the same live-data definitions.

To rebuild the catalog, prepare the pinned EdiabasLib reference and place the
BMW Diagnostics checkout next to this repository. The generator reads local PRGs
from the EDIABAS ECU and EnglishEcu directories.

```powershell
dotnet build tools/Batch.csproj -p:BaseIntermediateOutputPath=../out/batchobj/
python tools/generate_ef.py
python tools/package_ef.py
python tools/install_ef.py
python -m unittest discover -s tests
```

The offline replay exercises 2,064 signal mappings with 16,350 inputs, including
out-of-range values. The exported catalog contains the selector and read definitions.
Vehicle identities and PRGs remain local. On another computer `N57_PRG` names the folder with the PRG files and `N57_ORACLE` the built
`Batch.dll`. The profiles of 0.9.7 Release 3 are from the ECU folder of Rheingold 3.47.10.

Two levels of evidence, never mixed: **host** (PC tests, renders and a simulated car) and **build** (SH4 ELF and package
checks). Neither proves behaviour in a vehicle.

| Area | Host | Build |
|---|---|---|
| Model, TTL, derived values (boost, power) | pass | n/a |
| Messages, commands, snapshots | pass | n/a |
| Profile v1/v2/v3 parser, decoding vs EdiabasLib (26 signals, 224 comparisons) | pass | n/a |
| Entry, covered screen, session kept and restarted, settings, screens of the user | pass | n/a |
| Screens file: parser with limits, errors and random input (ASan and UBSan), import, refusal and return to the standard screens | pass | n/a |
| Pages of the screens file at 800 and 1280; standard pages identical, pixel by pixel, to 0.8.0 except Settings | pass | n/a |
| Web editor preview against the same pages drawn by the PC test, pixel by pixel | pass | n/a |
| Web editor in Chrome on a PC: a design, the four standard pages, both screen widths, the dialog for the car | pass | n/a |
| Own pages with values the control unit does not give: message at every size, 800 and 1280, nine languages | pass | n/a |
| Bars, shift lights and dials of an own page glide between two samples, and jump when frames are slow | pass | n/a |
| Position and speed in the CSV log, from synthetic Parcels | pass | n/a |
| Shared diagnosis service of CFW in front of a simulated car: identification, reads, reconnection | pass | n/a |
| Refused, unanswered, missed and late replies: session kept, values never mixed, reason in the CSV | pass | n/a |
| Several values per request: `2C F0`, `F303` and `2C 10`, smaller groups when refused | pass | n/a |
| LVGL pages at 1280x480 and 800x480 | pass | n/a |
| G series and Sport, with and without a gearbox and oil pressure, for every engine in nine languages at 800 and 1280; drawing code with ASan and UBSan | pass | n/a |
| G-force: requests and answers of each stability control and of the F series chassis management (synthetic, positions and factors compared with BMW's files in the EDIABAS simulator) | pass | n/a |
| Intake and EGR page and G-force layout, nine languages, both colours, 800 and 1280; buttons of the DPF tab by turning and moving | pass | n/a |
| Blue pages pixel by pixel equal to 0.9.7.7 except for the new button, setting and alternator card; Sport except the message for a hot temperature and missing values | pass | n/a |
| Gearbox: requests and answers of GS19B, GS19D and F series (synthetic, from BMW's files), lost answers, no gearbox | pass | n/a |
| Monitor and Tests pages: every card and button reached by turning and by moving in each direction, Back leaves (simulated keys) | pass | n/a |
| Gearbox page, its card and the oil warning (synthetic), nine languages | pass | n/a |
| Data stored with a fault, 59 engine control units: made-up replies read as BMW's files read them in the EDIABAS simulator | pass | n/a |
| Sport mode follows the lever on every tab; each mode keeps and saves its own layout; all seven layouts and every page in both colours | pass | n/a |
| G-force: lost answers at the beginning and later, an unknown unit, a refused request, the code on the screen (synthetic) | pass | 0.9.7.9.1 showed no values in an E92 330d; 0.9.7.10 not tried yet |
| Every Live layout, Monitor and DPF after a simulated drive equal to the page painted anew, pixel by pixel | pass | n/a |
| Power and torque scales: growth, wrong single values, units, file, same end on every layout and own page | pass | n/a |
| No oil pressure sensor, N53 or N54, cylinders counted, friction taken off the torque (simulated cars) | pass | n/a |
| Values refused directly are asked for through `F303`, also those only some engines have | pass | n/a |
| Engine that refuses every value added in 0.9.7 Release 3: the others are read as before | pass | n/a |
| Acceleration times, tyre answers, warnings and their limits (synthetic values) | pass | n/a |
| Screens of this fork in US units (°F, psi, miles, 0-60 and 60-130 mph) at 800 and 1280 | pass | n/a |
| Only functions and services that CFW gives to isolated apps | n/a | pass |
| Package: closed file list, receipt, hashes, SH4 ELF | n/a | pass |

DDE identification `1A 80` over MOIP 06/F7 was answered in an E90 on 2026-12-20.

## Targets, not guarantees

Refresh period 33 ms (at most 30 FPS; the real rate is in the `perf:` log), fast signals up to 10 Hz, temperatures at 1 Hz, DPF every 5 s. Neither the build nor an
emulator guarantees them. The first car check is done parked; driving checks need a passenger.

## Car checklist

1. Cold start from the menu: the page opens and the overlay appears .
2. Identification: status shows the DDE identity, not "DDE sin identificar".
3. Live values on every page against INPA or ISTA, at idle and under load.
4. Close; no write service ever appears in the trace.
5. Back and Menu leave cleanly; PDC takes over and gives the screen back.
6. Language: Spanish and English, and switching while open.
7. CSV logging and export to USB.
8. 30 minutes, stable.

## Engine check and pull recorder

Host: `tests/test_check.c` (logic) and `tests/test_ui.c` (screens at 800 and 1280 pixels, simulated values). Also tried in
a car with the N57. The limits of the engine check are general guide values, not checked against BMW data, and the rate at which a car
delivers the values of the pull recorder has not been measured.

## Known open points

- Concurrency with BMW's own use of MOIP testers F7 and FA.
- Scales of the signals read from `MESSWERTETAB` (injection, soot, ash, pedal, corrections) are derived from the PRG table and untested against a reference tool.
