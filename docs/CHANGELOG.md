# Changelog

Versions follow `N57_VERSION` in `include/n57/core.h`.

## 0.9.7 Release 10 (0.9.7.10)

**Changed**

- **Two modes, blue and red, kept apart.** With the lever at D/S every page is black and red, Settings included; otherwise every page is blue. All seven layouts
  exist in both, and each mode remembers the one you chose in it. The layout itself no longer changes the colours.
- The mode changes on every tab, not only on Live.
- **Settings > Colours** is gone. **Settings > Layout** is the layout of the mode you are in, and **Settings > Red style** is the only setting for the
  colours: **Auto (D/S)**, **On** (always red, also for cars with a manual gearbox) or **Off** (always blue).
- **G series** shows the speed of the car in the middle, above RPM and boost.
- **G-force**: the dot is always there, red with values and grey in the middle without.
- The car on Overview and G-force has a red outline in red, not a yellow one.

**Fixed**

- **G-force without values**: two lost answers at the beginning made the app take an E series car for an F series one, and it stopped asking until the
  engine was identified anew. It keeps asking now, and tries the other way of asking when a control unit refuses the first one.
- When there is still no data, a short code under the g-meter says what the control unit answered.

## 0.9.7 Release 9.1 (0.9.7.9.1)

Takes the place of Release 9, which was withdrawn, and has all of it.

**Fixed**

- **Clearing faults on the E series**: the Faults tab sends `14 FF FF` now, the request in BMW's own files for all of these control units. Some refused
  the earlier `14 FF 00` or did nothing. As in BMW Diagnostics 0.5.2 by josemalm32. The F series was right already.
- **Engine missing from a fault scan**: when the engine control unit does not answer the first request of a scan, it is asked once more. It was sometimes
  missing from the list until the next scan. As in BMW Diagnostics 0.5.1.
- When the diagnosis service is not available, the code of the error comes first in the message, so that it is not cut off. As in BMW Diagnostics 0.5.2.
- **Export logs to USB** while CSV logging is on: the last rows, still in memory, are in the export too. Found by
  [AdamOnDrive](https://github.com/AdamOnDrive).

## 0.9.7 Release 8 (0.9.7.8)

**New**

- **G-force** layout on the Live tab: a g-meter in the middle, the car with the speed of each wheel, steering angle, brake pressure, and the highest
  values for braking, accelerating and left and right bends. The values come from the stability control of the E series (E6x, E7x, E8x, E9x), and
  on the F series from the chassis management and the stability control.
- **Intake and EGR** page on the DPF tab of most N47 and N57 and of the B37, B47 and B57 diesels: EGR valve, throttle, swirl flaps and turbo vanes with the value the engine
  asks for, air flow, boost, intake air, exhaust, and the temperature after the EGR cooler on cars with that sensor.
- **Settings > Colours**: **Auto** makes every page black and red while the Sport layout is on, **Blue** and **Red** keep one of them.
- **DPF regeneration and the distance since the last one** on eight older diesel control units (M47, M57 and M67), and **injector corrections** on nine
  of the oldest.
- **Alternator current** on the Monitor tab and **alternator load** for your own screens, on engines that give them.
- The screen editor knows the eleven new values.

**Changed**

- In red, a temperature that is too high is announced in a filled red box.
- **Reset session peaks** also clears the highest g values.

## 0.9.7 Release 7 (0.9.7.7)

**Changed**

- **Lower temperature limits for diesels**: coolant is red and warns from 110 °C instead of 117, oil from 125 °C instead of 148. Petrol engines
  keep 117 and 148. This counts for the colours, the warnings on the Live tab and the pop-ups. **Settings > Warning limits** shows the limit for the engine
  in the car, and a limit of your own still takes its place. The diesel ones are guide values from what owners report, not BMW's.

## 0.9.7 Release 6 (0.9.7.6)

**Changed**

- **G series** layout: the highest power and torque of the session are written in yellow under the numbers, as on the round dials, without a mark on
  the scale.
- **Bars** layout: the same text is larger, as large as on the round dials.
- **Sport opens faster** when the lever goes to D/S or the Sport button is pressed: the gearbox is asked more often for just these, and the dials are
  painted beforehand. In a simulation: about 0.3 instead of 0.5 seconds for the lever (at most 0.6 instead of 1.3), and 0.6 instead of 1.7 for the button
  (at most 0.9 instead of 3.6). Going back to D is faster too.

## 0.9.7 Release 5 (0.9.7.5)

**Changed**

- **G series** layout: power and torque are on the scales now, with RPM and boost between them.
- **Oil pressure** between the scales of the G series and the dials of the Sport layout, on engines that give it and once the sensor has shown some.
- The highest values of a drive in D/S are no longer shown after it. The layout before simply comes back.

**Fixed**

- **Tests** (acceleration times, engine check, pull recorder, gearbox) could hardly be reached: on the Monitor tab only moving down went to it, and
  moving right or turning left for another tab. Now moving right goes from Edit to Tests, and on the Tests page and the pages behind it turning or
  moving in any direction goes to the next card or button. Back leaves them.

## 0.9.7 Release 4 (0.9.7.4)

**New**

- **Sport** layout in black and red: the round dials of Gauges for power and torque, and between them the gear with D, D/S or M, RPM, boost, the temperature of
  the gearbox oil and a note when the converter is locked. A short red line runs across the top when it opens.
- It **opens by itself when the lever of an automatic gearbox goes to D/S**, and the layout before it comes back in D. Only on the Live tab; a layout
  picked by hand stays until the lever moves again. **Settings > Sport layout in D/S** turns it off.
- **Gearbox** values, read-only: GS19B and GS19D of the E series, and the eight-speed automatic of the F series without D/S. A gearbox that
  does not answer is left alone. The answers are written to the plugin log (`gearbox:`), because D/S has not been seen in a car yet.
- **G series** layout: two angular scales that fill from the bottom, RPM and boost, with power and torque between them, and oil and coolant at the top.
- **Gearbox page** under **Monitor > Tests**: time in each gear, gear changes, slip of the converter, current and highest oil temperature.
- After a drive in D/S, its highest power, torque, boost and gearbox oil temperature are shown for six seconds.
- **Gearbox oil**: blue while cold, and a warning on every Live layout above 125 °C.
- **9,885 more fault descriptions** for 37 control units, mostly newer engines: DME_BX8, MEVD1724, S55, MEVD172Y, S63TU, N63TU, MSD80 and N73H. The
  D83BX7C0 (DDE 8) and DME8FF (DME 8) had none at all before. They are translated from BMW's German texts in the wording of the other lists.
- **Data stored with a fault** on petrol engines of the E series and on the engines of the F series: how often, at what mileage, and
  the values the engine kept, such as speed, temperatures and pressures. Other F series control units show frequency and mileage.

**Changed**

- The mileage stored with a fault of the ME9N45 and MEV9N46L was 20 % too low: these count in steps of 10 km, not 8.
- The stored data of the N73H (V12 with hydrogen) used the values of another variant.
- The **Gauges** layout has the same round dials in the colours of the app. The highest power and torque stand in the gap at the bottom of
  the dial, with a yellow mark on the scale.
- The number of the scale beside the needle is larger.
- The settings file has one line more. An earlier version of the app does not read it and starts with its usual settings.

## 0.9.7 Release 3 (0.9.7.3)

All engine profiles were made again from BMW's own files and compared with BMW's own calculation on a PC. The new values have not been
tried in a car of every engine.

**New**

- **Power and torque scales that grow with the engine.** They start at 300 hp (240 kW) and 600 Nm. When the engine goes past the end for a
  moment, the next scale comes and stays, also after a restart, for each engine control unit. The same scale on Gauges, Digital, Bars and
  your own screens; before, some bars ended at 220 kW and others at 360 or 480.
- **Oil pressure** on 31 engine control units: N43, N53, N54, N51/N52, N55, N13, N20, S55, N63, S63, B38, B37, B47 and some N47 and N57. On the
  Overview it takes the place of the fuel pressure once there is some; also on the Monitor tab, in the CSV log and in the screen editor.
  After 8 seconds with the engine running and no pressure at all, the car has no sensor and the value goes.
- **Tyre pressures on the E series** with tyre pressure sensors, and on the F01, F07, F10 and F12. A tyre counts as low 0.3 bar under what
  the car was set to.
- **Petrol engines** give more values: rail pressure and its target, target boost, wastegate, low-pressure fuel, accelerator pedal, battery
  current and temperature. M3, M5 and M6 (S65, S85): coolant, torque, power, air flow, lambda, ignition, throttle and more, 18 values instead of 5.
  Older engines (N45, N46, N62, N73, M54): ignition, throttle, lambda and pedal where BMW has them.
- **Pull recorder** on petrol engines with a turbo.
- Battery current and temperature on the N57, N47, B37 and B47 of the F series and on DDE 6.
- Three more engine control units: DDE 8.12, and DME 8.4 and 8.8.

**Changed**

- **Throttle in %** on every engine. BMW gives degrees on the N43, N51, N52, N53, N54, N63, N74, S54 and M54, which were marked as %; now 90° is 100 %.
- **Power and torque of the N43, N51, N52, N53, N54, N63, N74 and S54** without the friction of the engine, which their control units leave in. They
  read a little lower and mean the same as on the other engines.
- The **Minimal** layout is gone. Who had chosen it gets Gauges.

**Fixed**

- **N54, N53, N74 and N63**: intake pressure and boost are read after the throttle over the whole range. The sensor used for the N54 of the F
  series since Release 1 ends at 1.2 bar, so real boost did not show.
- **N43, N45, N46, N51 and N52 of the E series**: the intake pressure is the one in the manifold. Before, another value was read.
- **Cylinders 5 and 6**: on the N57 with control units D72N47A0 and D73N57E0 they are there, on the N47 with the same ones they are not. Cylinder 1 of
  D73N57C0 has the same resolution as the others.
- Target boost and wastegate no longer show on the N43 and N53, which have no turbo. On the N54 of the E series they come with the first boost.
- F-series diesels that refuse direct requests also give oil pressure, battery current, battery temperature and charging target.
- A value that an engine never answers no longer makes the app connect again.

**Unchanged:** all values of the N57 with control unit D73N57B0.

## 0.9.7 Release 2 (0.9.7.2)

**New**

- **Overview**, a fifth Live layout: the car from above with oil, coolant, fuel pressure, boost, intake air and battery, and a value at
  each wheel. The DPF lights up on the car while it cleans itself, the bonnet is blue when the engine is cold and red when too hot.
- **Tyre pressures and temperatures** on the Overview, on cars that measure them (F series; on the E series with RDC the temperature only).
- **Warnings** at the top left of every Live layout: coolant or oil too hot, low tyre, battery not charging, DPF cleaning itself.
- **Tests** page on the Monitor tab, with acceleration times, engine check and pull recorder. The pull recorder was on the Charts tab.
- **Acceleration times**: 100-200 km/h (60-130 mph) as well as 0-100 km/h (0-60 mph), with splits, only while the page is open, and
  a button to clear the times. The old 0-100 times are kept. It replaces the 0-100 Live layout; who had chosen that one now gets
  the Overview.

**Changed**

- Coolant is blue until 80 °C, like oil until 75 °C. Both are red when too hot: from 117 °C (coolant) and 148 °C (oil), or over
  your own limit. The pop-up for coolant or oil too hot uses the same limits, also when none was set.
- Larger text in the tabs and at the top right of every page.
- Temperatures show °C or °F on every page. The same names for boost, power and torque on every Live layout.

**Lighter**

- Bars, needles and numbers repaint only what moved. In the same simulated drive on a PC, half to two thirds less is painted on the
  Live layouts (one fifth less on Bars).
- A value goes from the reader to the screen when it is new, instead of being repeated all the time.

**Fixed**

- An acceleration run is not missed when the page is opened with the car already standing.

## 0.9.7 Release 1 (0.9.7.1)

Changes since 0.9.5 Release 4. The base is now version 0.9.7 of the original (before: 0.9.5).

- **Speed of the car**: the CIC sends it in tenths of km/h, and the app expected another format. The **0-100 km/h (0-60 mph) timer**
  and the `speed` rows of the CSV log now get it. Before, the speed was not understood.
- **N54 of the F series (MSD87)**: intake pressure and boost come from the manifold sensor. The value used before stayed below the
  atmospheric pressure and went blank on throttle.
- The battery voltage fix of 0.9.7 was already in this fork.

**Unchanged:** the design, languages, pages and settings of this fork. The other engines read the same values as before.

## 0.9.5 Release 4 (0.9.5.4)

- Faults tab: the **names of the control units** are in German, as BMW writes them, for example `Zentrales Info Display`. They were
  in English before. The fault descriptions stay in English.
- Smaller package: the 85 engine profiles are no longer added as files, because the same ones are inside the program. Icons that
  were never shown are gone from two fonts.
- Nothing else changes.

## 0.9.5 Release 3 (0.9.5.3)

- **Fault descriptions in English for all control units**: 108,975 descriptions in 566 fault lists. Before, only the D73N57B0 was
  complete.
- German names of CAN messages and signals stay, so that you can search for them, with their meaning in English next to most of them:
  `Message (torque request from DSC, DREHMOMENT_ANF_DSC, 0xB6)`.
- Corrects wrong English of BMW, such as "Embassy" for a CAN message.
- The fault codes themselves and everything else do not change.

## 0.9.5 Release 2 (0.9.5.2)

- **Four new languages: Dutch, Portuguese, Polish and Russian**, in all pages, settings and messages.
- With **Settings > Language** on **Auto** the app follows the CIC in these languages too. It uses English when the CIC is in a
  language that the app does not have.
- The pop-ups are drawn by the CIC with its own font. In Polish they have no Polish accents. In Russian they are in Russian on a
  CIC that is itself in Russian, and in English on any other.
- Fault descriptions stay as they are in the catalog, as in every language.
- The pages in the other languages do not change.

## 0.9.5 Release 1 (0.9.5.1)

Changes since 0.9.1 Release 7. The base is now version 0.9.5 of the original (before: 0.9.1).

**Units and power**

- New **Units** setting: as set in the car, metric or US (°F, psi, miles, lb-ft). It applies to every screen, including the
  dials, bars, Monitor tab, engine check, pull recorder, DPF history, fault details, alerts and your own screens. The CSV log
  and the numbers in the screens file stay metric.
- With miles, the 0-100 km/h timer becomes a 0-60 mph timer with best times of its own.
- 2009 CICs do not tell apps their units: choose metric or US there.
- Power is now shown in **kW** by default (before: hp). PS (CV in Spanish and Italian, ch in French) is new beside kW and hp.
  A saved choice is kept.

**Engine values**

- **Battery voltage** is now the one the engine control unit measures, on 84 of the 85 engine control units (all but EDME82),
  including M57 / M47 and E series petrol engines, which had none before.
- Battery current, temperature and charging target stay, only on the DDE 7 diesel control units of the N47 and N57.
- The battery values can now be put on your own screens. The screen editor and the CSV analyzer know them.
- **Lambda** before the particulate filter on 26 diesel control units (M47, M57, M67, N47, N57, B37 and B47 whose BMW table has
  it): on the DPF tab, in the CSV log and on your own screens. No value is shown above 16, as with the throttle closed.
- **Oil temperature** on the M47, M57, M67, N47 and N57 diesels with DDE 6 or DDE 7 is now the one the engine sends to the
  instrument cluster. Before it could be several degrees off or wrong.

**CSV log**

- The log no longer stops 20 seconds after you leave the app or the camera or PDC covers it. It ends when you turn it off, or
  after 5 minutes without values from the engine.

**Fixes**

- The `dde.profile` file is no longer in the package. Where it applied, it replaced the built-in profile and hid the new oil
  temperature and two DPF values of the CSV log.
- Fixed a fault of the original 0.9.5, where the battery voltage was never asked from the car.

**Unchanged:** the design, layouts, Faults tab, pop-ups, languages and settings of this fork.

## 0.9.1 Release 7 (0.9.1.7)

- Bars, shift lights and the dials of your own pages move at the same steady speed as the needles of the Live dials,
  instead of jumping or slowing into each new value. They jump again while frames are slow.
- Code tidy-up with no change on screen: the BMW lists, switched off since the start of this fork, are removed
  (`src/bmw.c`), together with unused texts and functions.

## 0.9.1 Release 6 (0.9.1.6)

Car app:

- On your own screens, a value the control unit of the car does not give is marked "Not available on this engine" ("Not
  available" in small boxes and chart legends), in all five languages. Before, the box showed `--` for good.

Screen editor:

- The preview is rebuilt from the current app: the new look, the Live, Monitor, DPF and Charts pages, and the Faults tab.
- Fixed: after the Faults page was added, your own pages were previewed with the wrong page number.
- The BMW lists mode is removed, because this fork has no BMW lists.
- The exact control unit can be chosen after the engine; only its values are then offered.
- `tools/build_web.py --local` builds the preview with an installed Emscripten.

## 0.9.1 Release 5 (0.9.1.5)

- **Battery and charging** on the Monitor tab: voltage, current, temperature and charging target on the DDE 7 control units of
  the N47 and N57; voltage only on F series control units; nothing on M57 / M47 and E series petrol engines.
- Battery current is positive while charging and negative while discharging.
- A value the control unit refuses is hidden after a few attempts.
- The four battery values are in the standard Monitor page (add them with **Edit** if you have arranged your own) and in the
  CSV log, as signals 36 to 39. Their names are in all five languages.
- M57 / M47: the DPF history and its pop-up are hidden, because these control units do not say when the DPF regenerates.
- README: a table of what works on which engine.

## 0.9.1 Release 4 (0.9.1.4)

- Settings in sections: Display, Pop-ups, Warning limits, Logging, Engine and screens. The pop-ups have on/off switches.
- Translation fixes: "Could not start service" and "mg/cycle" showed in the wrong language; the Italian coolant dial said
  "AGUA".
- Version 0.9.1.4, so the installer updates an earlier 0.9.1 by itself.

## Fork of 0.9.1

- Sport displays design on every page, new Gauges and Bars layouts, hp, session maxima, blue cold oil, steadier needles.
- Faults tab with the logic and catalog of BMW Diagnostics; English fault texts for the D73N57B0.
- Monitor tab (Engine before) that the user arranges; German, French and Italian; language in Settings.
- The entry is called Live Monitor and opens the graphic view. The BMW lists are off (`N57_BMW_LISTS` in `src/main.c`).
- The web editor and its preview were not changed: they still show the original look.
- Pop-ups on the BMW screen while the monitor is closed: DPF regeneration started, finished or interrupted, coolant or oil
  over your limit, and engine oil warm. Each kind can be switched off in Settings.
- History of DPF regenerations, on the DPF tab.
- Engine check at idle (Monitor tab): injector corrections, rail pressure, boost, DPF back pressure and coolant against guide
  limits, with earlier results.
- Pull recorder (Charts tab): boost and rail pressure against target over ten seconds of acceleration. The Charts tab has two
  buttons, **Pull recorder** and **Change lines**.
- 0-100 km/h timer with the five best times, as a fifth Live layout.
- With the CFW fork the monitor can start with the CIC, without taking over the screen.
- When the car does not answer in the background, it is asked every 30 seconds instead of every 2.
- The Settings list scrolls.

## Screen editor - Redesign (web only)

- The editor starts with the engine, by its usual name (N47, N57, N54...), and a gallery of ready-made pages drawn with the values
  that engine gives.
- Values are chosen from a list with plain names and a search, by clicking or dragging. A full page makes room by itself, and
  elements change places when one is dragged onto another.
- The look of an element (dial, number, bar, chart, shift lights) can be changed afterwards. Colours, scale and colour zones start
  from usable values.
- **Take to the car** checks the design, saves it straight to the USB drive in Chrome and Edge, and shows the steps in the car.
- The file format is the same: designs made before open as they were.

## 0.9.1 - Without fault codes

- The Diagnostics page and the fault code list are gone, in both views and in the screen editor. BMW Diagnostics reads the fault
  codes of every control unit, the engine included.
- Settings shows which engine ECU was found, next to the choice of ECU.
- When the ECU stops answering the app shows Settings, and goes back to the first page as soon as it answers again.

## 0.9.0 - Your own screens

- The pages of the graphic view and the BMW lists can be designed in a web editor and imported from the USB drive with
  **Settings > Import screens from USB**. **Back to the standard screens** undoes it. Without a file nothing changes.
- The CSV log also has the position and speed of the car (`lat`, `lon` and `speed` rows).
- A CSV analyzer in the browser: charts, map, acceleration runs and a report. The files are not uploaded.

## 0.8.0 - Isolated app

- The app runs in a process of its own and no part of it is loaded in the BMW interface. A failure of the app no longer restarts
  the CIC. The renderer, the collector and the overlay recovery are now one `app.so` that CFW starts and watches.
- It is built with a free SH4 GCC and the CFW SDK, without the QNX SDK. LVGL is the one of CFW.
- The BMW pages and the graphic view share the values: changing from one to the other does not identify the engine again.
- **Export logs to USB** writes to `CFW_DATA/n57-monitor/` on the stick. Logs of earlier versions stay in
  `data/n57-monitor/logs/` of CFW and the app does not see them: export them before updating.
- Needs CFW 0.12.0.

## 0.7.2 - Intake pressure on the F-series N52

- N52 of the F series (MSV90): the intake pressure is read from the manifold sensor (`4202`). Before, the app asked for the
  pressure before the throttle (`4205`), which belongs to turbo engines, and the value stayed blank. Relative boost, which
  derives from it, was blank too.

## 0.7.1 - Blank values on F-series petrol engines

- A value that the ECU does not give through the dynamic block F303 is read directly (`22 <did>`). Before, only the opposite
  was tried and the value was turned off. It affects boost, manifold and atmospheric pressure, oil, ignition, lambda and
  throttle on Bosch petrol ECUs such as MEVD17, MSD87, MSV90, N55, S55, N63TU and S63TU.
- The CSV log says why a value is missing: `error` rows with the answer of the ECU and the request.

## 0.7.0 - The pages as BMW lists

- The entry opens a menu: **Graphic view** is the full-screen monitor of before. **Driving**, **Engine**, **DPF** or
  **Petrol**, **Fault codes** and **Settings** open the same data as normal lists of the CIC, without an overlay.
- The values refresh twice per second and the cursor stays where it is. Pressing a value shows the session peaks.
- Fault codes are read from the list; pressing one shows its conditions. Long lists are split in parts.
- Settings uses the check marks of BMW: power unit, personal warnings and their limits, second engine ECU and CSV log.
  They are shared with the graphic view.
- The OPTION key resets the peaks, exports the logs and turns the CSV log on or off.
- Going back to the menu keeps the engine connected for 20 seconds, so the next page opens with its values.
- Needs CFW 0.11.0; the BMW pages appear when CFW offers its list screen.

## 0.6.0 - Shared diagnosis

- The app reads the engine through the shared diagnosis service of CFW instead of a connection of its own, so BMW Alerts and
  BMW Diagnostics can run at the same time without disturbing it. The app on the screen goes first.
- A block of values is cleared, defined and read as one request that no other app can interrupt.
- The service finds the route to the engine and keeps it for the other apps.
- There is a pause of 10 ms between requests to the car. It is not noticeable on the pages; with the CSV log on, which reads
  without rest, fewer values per second are recorded.
- Needs CFW 0.11.0.

## 0.5.10 - RPM and power back, layouts on every engine

- The four Driving layouts work on every engine with a Driving page. They needed RPM, boost, power, torque, oil and
  coolant all at once; without one of them the page fell back to plain cards and changing the layout did nothing.
  Missing signals are replaced by others the engine has (manifold pressure, air flow, intake, throttle, ignition,
  accelerator, rail, exhaust) and the free space is shared out.
- RPM, torque and estimated power appear again when the ECU gives RPM and torque in one reply: the screen ignored that
  message. It affected 24 petrol profiles (MSD80, MSD85, MSD87, MSV80/90, MEVD17, N55, S55, S63) and, since reads are
  grouped, the diesels too.
- Estimated power no longer disappears when RPM and torque are read one after the other: up to 1 s apart is accepted,
  before 0.2 s. With the CSV log on it was never recorded.
- Without boost, the second dial shows coolant or oil temperature.
- N62 TU (`N62_TUE2`): ignition advance and throttle, taken from the reply that was already read. It adds the Petrol
  page. Oil temperature is not read: the ECU only gives it through service 30, which this app does not send.

## 0.5.9 - Several values per request

- The values on screen are read together, up to eight reads per request, so they refresh several times faster. It
  applies to KWP petrol (`2C F0`), UDS (`F303`) and KWP diesel (`2C 10`) engines.
- Each value is read alone once first. One the ECU does not have never joins a group. If the ECU refuses a group or does
  not answer it twice, groups are halved; the log states it as `values per request limited to`.
- A value out of range no longer counts as a connection failure. Three in a row closed the session.

## 0.5.8 - A missed reply does not blank the screen

- A reply that does not arrive in time no longer closes the diagnosis session. Before the next read the ECU is asked
  to identify itself, so a late reply is never taken for another value. The session is reopened after three failed
  reads in a row.
- The last values stay on screen until they expire while the connection is recovered.
- Registry notices of the CIC no longer end or prevent a session.
- The log states why a MOIP session could not be opened or was lost, and the MOST error code.

## 0.5.7 - Values refused or answered without the mode

- UDS diesels of the F series: when the ECU refuses a direct read (`22 <did>`, NRC 31), the same value is read
  through the dynamic block F303. It affects the accelerator, oil, torque, soot, ash and injector corrections.
- A value the ECU does not have is disabled on its own. It no longer closes the session, which made every other
  value blink.
- The answer NRC 31 to clearing a dynamic block that is not defined yet is not an error.
- The log states the diagnosis index of the ECU and the profile chosen.
- KWP petrol engines (MSD80, MSV70, MEVD17 and others that read through `2C F0`): the answer `6C F0`, without the
  mode, is accepted. It was taken as an error, which closed the session and left every value empty.
- The log keeps the raw reply when it does not match the request.

## 0.5.6 - Accelerator at full throttle

- The accelerator shows 100 % at full throttle. The rounded scale gave 100.007 % and the value was discarded, in
  16 engine profiles.
- The log keeps the raw reply of every discarded value.

## 0.5.5 - Stay open while the screen is being sent

- Fixes the app closing with *Service not responding* three to four seconds after opening. The graphics process
  reported only after drawing, and two full screens in a row took longer than the supervisor waited.
- The first screen is drawn once, already in the CIC language.

## 0.5.4 - Fast screen and reliable identification

- Only the areas that changed are sent to the display. Since 0.5.0 the whole screen was sent on every change,
  about one second each time, and it was sent all the time even with nothing new. The CPU load also kept the
  diagnosis service of the CIC from answering.
- The renderer always leaves at least half of the CPU free.
- Identification asks KWP and UDS in one session per diagnosis instance and keeps the instance that answered.
  A lost connection is repeated instead of starting a search of up to 40 s. The status line shows the instance
  being tried, or that the ECU does not answer.
- The log states why a MOIP session could not be opened.

## 0.5.3 - Fix the crash before the ECU is identified

- Fixes the graphics process closing about two seconds after opening the app, on every car, from 0.5.0 to
  0.5.2: the page shown until the ECU is identified had no status label.
- Diagnosis instances are tried in the order the CIC offers them. A CIC without F7 (F10) goes straight to FA,
  for KWP and UDS, and the instance that answered is tried first after a lost connection.

## 0.5.2 - Start on CFW older than the build SDK

- Fixes "Update CFW: missing graphics, keys or focus" on CFW versions before 0.9.1. The module compared the
  host structure with the full size in the build SDK; it now requires only the fields it uses.
- UDS identification also tries the other diagnosis instances the CIC offers after F7, FA and F4.
- The plugin log records the `06/xx` instances of the MOIP registry and every session that cannot be opened.

## 0.5.1 - UDS identification over MOIP

- UDS engine ECUs (F-series, e.g. D73N57E0) are identified over MOIP instead of the local HSFZ router,
  which does not reach the CAN buses. Testers F7, FA and F4 are tried in turn.
- `22 F150` binds the profile. When it gets no answer, `22 F18C` (ECU serial) is requested and logged to
  show whether the route reaches the ECU; the identity stays unverified.
- DDE6 (M57N2, EDC16: D60M57A0/D0, D62M57A0/B0) and D60M47A0, D63MM670/SM670: per-cylinder smooth-running
  quantity correction (`InjVlv_qFBCCyl`, KWP `2C10 177A..177F`, mg/stroke, signed) on the corrections page.
- CSV export: signals 34 (filtered DPF pressure drop, `Exh_pFltPPFltDiff`) and 35 (uncorrected,
  `Exh_pPFltDiff`) in hPa for DDE7.x. Read only while logging; not shown on screen.

## 0.5.0 - Racing look, layouts, petrol engines, faster rendering

**Look**
- Full-screen data: no header. ECU identity lives on the Diagnostics page; a status bar appears above the
  tabs only for alerts, missing data and on Diagnostics.
- Racing style: carbon black, white figures, red highlights and needles, square panels with a coloured
  top edge per value type, captions in capitals.
- Four Driving layouts: gauges, digital with shift lights, bars and minimal. Up/down on the Driving page
  or the Settings row switch them; the choice is saved (settings version 3).
- RPM shift lights: 24 segments filling green, yellow and red.

**Performance**
- LVGL refresh period 33 ms instead of the SDK default 66 ms; widgets updated at the same rate.
- LVGL direct mode: drawing goes straight into the presented frame, no intermediate buffer or copy.
- Flat fills instead of gradients; static LVGL built with `-O2` for SH4.
- Gauge needles glide between samples and repaint only their own area; gliding switches off while the
  average frame takes longer than 40 ms and back on below 25 ms.
- Collector runs due jobs back to back and sleeps only when idle.
- `perf:` line in the plugin log every 5 s (fps, render, present, update, pixels per frame).

**Engines**
- Six petrol values: ignition advance, lambda bank 1 and 2, throttle, wastegate duty, low-pressure fuel.
  Petrol engines show the **Petrol** page in place of DPF.
- 31 petrol profiles regenerated: MSD80/MSD81 (N54, N53) from 10 to 16 values; MSD87, MEVD17, N55, S55,
  N63TU and S63TU also gain oil temperature, manifold and barometric pressure.
- Profile generator reads Bosch UDS DMEs through `STATUS_BLOCK_LESEN` (dynamic block F303).
- KWP ECU selection uses the nearest lower diagnostic index of a known variant, as the EDIABAS group file
  does: N54 MSD80 and MSD81 with newer software are recognised.
- Signal sets are 64-bit masks (`N57Mask`, wire `%llx`); host tests build as C99.

**Build**
- `--sh4 --dev` also packages against a CFW SDK other than the locked revision; the receipt records
  `cfw_sdk: unpinned-development`. The LVGL contract is always enforced.

## 0.4.0 - BMW CIC Live Monitor

- Enable 85 built-in E/F profiles with automatic KWP and UDS selection.
- Add primary and secondary ECU selection in Settings.
- Adapt gauges, alerts, charts and DPF navigation to the selected ECU.
- Keep the CFW identifier and settings directory for upgrades.

- Add a batch EdiabasLib bench and native replay checks for unverified engine profiles.
- Decode B8 length headers on the bench. Validate the single-measurement KWP F0
  definition sequence, response prefixes and width before accepting a profile.

## 0.3.11

- Identify primary DME and DDE variants using BMW Diagnostics in the private build.
- Select verified read profiles by ECU and full identity. Allow direct KWP 22 reads.
- Filter pages, cards, favorites and alerts by available signals. Support explicit DPF absence.
- Add an offline KWP candidate generator. Candidate files remain outside releases.

## 0.3.10: read only what is on screen
- The collector reads only the signals on screen (page cards, chart favorites, alert limits and derived inputs); it
  reads everything only while the CSV log is on. New `N57/1 PAGE <page> <mask>` message and `n57_needed()`.
- SDK pin moved to `398716a` (CFW 0.8.8 runtime plus the diag library changes); LVGL contract and SDK headers unchanged.

## 0.3.9: production package
- LVGL is linked statically into `n57-render`; shared LVGL/UI dependencies are rejected by the verifier.
- Removed reference screens, V850 and node checks, and identification tools from the ZIP.
- SDK pin moved to `590789d`; LVGL contract unchanged.

## 0.3.8: localisation
- Native menu, LVGL pages, states and common faults in Spanish and English.
- Language follows `mmi.language` and is synchronised as `LANG es|en` with READY and ALIVE.

## 0.3.7: D73N57B0 faults
- KWP fault list `18 02 FF FF`; detail `17` limited to the last listed index, with verified profile and
  identity. The answer must be `57 01` with the requested code.
- Regeneration shown in hexadecimal.

## 0.3.6 to 0.3.4
- 0.3.6: values survive lost MOIP replies; KWP fault prefix fixed. `BENCH_RAW` replays a car response through the PRG oracle.
- 0.3.5: the KWP profile also reads `MESSWERTETAB` entries: torque, injection, soot, ash, pedal and cylinder corrections.
- 0.3.4: `dde.profile` is also loaded from the app folder.

## 0.3.3: static LVGL
- The shared LVGL rendered white in the car while the CFW demo (static LVGL) worked. `--static-lvgl` links
  LVGL into the renderer.

## 0.3.2: late capabilities
- With CFW 0.8.6 `init` arrives with `caps=0` and the capabilities come later; the worker is now created
  the first time they are present.

## 0.3.1: minimal menu
- The menu is a single "Open N57 Monitor" row plus a status line. Demo and test entries removed.

## 0.3.0: DDE over MOIP
- Car logs showed MOIP 06/F4 reaches JBE, CAS and KOMBI but not the DDE; tester F7 or FA reaches the DDE,
  which speaks KWP.
- New `src/moip.c` and `n57_session_open_moip`; profile v3 generated from `D73N57B0` with `tools/kwp_catalog.py`.

## 0.2.x: UDS over HSFZ and Tester Assistant (superseded)
- 0.2.0 to 0.2.1: UI on shared CFW LVGL, `n57-restore`, SDK pins.
- 0.2.3: Tester Assistant (`F0`) carrier over local HSFZ; no HSFZ route to CAN existed.
- 0.2.4 to 0.2.6: spawn wrapper keeps the supervisor PID, IPC directory moved from `/tmp` to `data_dir`,
  `present_rect` dirty-box rendering for speed.
- 0.2.8: logging through CFW (`host->log`, `spawn_logged`).
- 0.2.9 to 0.2.17: car diagnosis builds, passive MOST/TDA capture and local MOIP check (all removed in 0.3.x).
- 0.2.13: `menu=VehicleInformation` in `plugin.ini`.

## 0.1: first implementation
- Model, calculations, navigation, scheduler and wire protocol; six LVGL pages; CFW native module with four
  SH4 binaries; EdiabasLib as a host reference for 26 signals with 224 native comparisons; independent review
  fixes (PID inheritance, atomic RPM/torque pair, callback revocation before shutdown).
