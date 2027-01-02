# BMW CIC Live Monitor

> **This version** is made and maintained by [pyr097](https://github.com/pyr097), with Claude. It is based on the
> [original](https://github.com/josemalm32/cic-live-monitor) by josemalm32.

**Live engine data and fault codes on the original BMW CIC HIGH screen.** RPM, boost, power, torque, temperatures,
rail pressure, DPF state, ignition and lambda, read straight from the engine ECU and shown full screen, driven with
the iDrive controller. No cable, no laptop, no adapter.

Runs as an isolated [CFW](https://github.com/pyr097/cic-plugin-framework) app on BMW E and F series cars with CIC HIGH.

![Live tab, Gauges layout](docs/images/drive-gauges.png)

![Live tab, Overview layout](docs/images/overview.png)

> [!TIP]
> **Recommended way to install:** [BMW CIC USB Suite](https://github.com/pyr097/bmw-cic-usb-suite), a Windows app that makes the USB stick for you. [How](#recommended-bmw-cic-usb-suite)

**More for your CIC:** xDrive control, Android Auto and CarPlay, [see below](#more-for-your-cic).

## What's new:

This is a **fork of [josemalm32/cic-live-monitor](https://github.com/josemalm32/cic-live-monitor)**, based on version 0.9.7.
The current build is **0.9.7 Release 10** (version 0.9.7.10). Compared with the original:

**Look**

- New design in the style of BMW's Sport displays, in dark blue on every page, and in [black and red](#colours) on every page while the gearbox is in Sport, or always.
- **Gauges** layout: round power and torque dials with a glowing band behind the needle, with RPM, boost, oil and coolant around them.
- **G series** layout: two angular scales for power and torque, with speed, RPM, boost and oil pressure between them, and oil and coolant at the top.
- **Sport** layout: the dials of Gauges with the gear, RPM, boost, oil pressure and gearbox oil between them, and oil and coolant at the top. On automatic cars
  it [comes by itself](#sport) when the lever goes to D/S, until you choose another one for Sport.
- **Bars** layout: four slanted bars for torque, power, boost and oil temperature.
- **Overview** layout: the car from above with the temperatures, oil or fuel pressure, boost, intake air and battery around it.
- **[G-force](#g-force)** layout: a g-meter, the speed of each wheel, steering, brake pressure and the highest values.
- Power in **kW** by default, the official unit in Germany (the original shows PS). hp and PS are in **Settings**; in
  Spanish and Italian PS is written CV, in French ch, in Dutch pk, in Polish KM, in Russian л.с.
- Power and torque never go below zero on the Gauges and Bars layouts, and no bar does.
- The highest power and torque of the session are marked in yellow on the dials of Gauges and Sport, and written in yellow on G series and Bars.
- Oil and coolant temperatures are **blue while cold and red when too hot**, wherever they are shown.
- Needles, bars and shift lights glide at a steady speed between samples, on your own screens too.
- Every screen of this fork follows the **Units** setting of the original: °F, psi, miles and lb-ft as well as metric.
- Larger tab names, and captions that shorten themselves instead of being cut off.

**Functions**

- New **Faults** tab, built on [BMW Diagnostics](https://github.com/josemalm32/cic-bmw-diagnostics) by the same author: scans
  every control unit, shows its faults with their stored data, and clears one unit or all of them after a confirmation.
- Fault descriptions in **English** for all control units, 118,860 in 569 lists. The names of the units are in German, as BMW writes them.
- The **Monitor** tab (Engine in the original) can be customised: choose which values it shows and in what order.
- **German, French, Italian, Dutch, Portuguese, Polish and Russian** as well as English and Spanish, following the CIC or chosen in Settings.
- The menu entry is called **Live Monitor** and opens the monitor directly, without a menu of views first.
- Session maxima survive the reversing camera and other menus. They start over after leaving with Back.
- **Pop-ups** on the BMW screen while the monitor is closed, for example on the radio or navigation: DPF regeneration
  started, finished or interrupted, coolant or oil over your limit, and engine oil warm.
- On your own screens, a value your engine does not give is marked **Not available on this engine**.
- **DPF history**: the last regenerations with distance, duration and soot, and the average distance between them.
- **[Intake and EGR](#intake-and-egr)** page on diesels: EGR valve, throttle, swirl flaps and turbo vanes against what the engine asks for.
- DPF regeneration, the distance since the last one and injector corrections on more of the older diesels.
- **Warnings on the Live tab**: gearbox oil too hot, coolant or oil too hot, a tyre low on pressure, battery not charging, DPF cleaning itself.
- **Tests** page on the Monitor tab, with the acceleration times, the engine check, the pull recorder and the gearbox.
- **Acceleration times**: 0-100 and 100-200 km/h (0-60 and 60-130 mph with miles), with splits and your five best times.
- **Tyre pressures and temperatures** on the Overview layout, on cars that measure them, E series included.
- **Oil pressure** on 31 of the 88 engine control units, and many more values on petrol engines (see [what works](#what-works-on-which-engine)).
- **Power and torque scales that grow with your engine**: they start at 300 hp and 600 Nm. If the engine gives more, they get longer
  and stay so, also after a restart. The same scale on every layout and on your own screens.
- Only values that mean something: no oil pressure without a sensor, no corrections for cylinders the engine does not have, no
  boost values on engines without a turbo.
- The Minimal layout of the original is gone; [the others](#live-layouts) show more.
- **Engine check** at idle on diesels: injectors, rail pressure, boost, DPF back pressure and coolant, each marked
  **Good** or **Take a look**, with earlier results kept.
- **Pull recorder**: ten seconds of hard acceleration drawn as curves of boost and rail pressure against their targets.
- **Settings** in sections, with an on/off switch for each pop-up.
- **Battery and charging**: current, temperature, charging target and alternator current beside the battery voltage, on the Monitor tab and on
  your own screens, on engines that give them.
- The [screen editor](https://pyr097.github.io/cic-live-monitor/editor.html) knows which engines give the battery values.

**Removed**

- The BMW-style lists (Driving, Engine, DPF and Settings) and the menu that led to them.

## Highlights

- **88 built-in engine profiles** for E and F series: diesel N47, N57, M57, B37/B47 and petrol N54, N55,
  N20, N63, S55, S63 and more. The ECU is identified automatically and the matching profile is loaded.
- **Seven layouts for the Live tab**: gauges, digital with shift lights, slanted bars, an overview of the car, G series, Sport and G-force.
- **Fault codes** of every control unit, with their stored data on diesel and petrol engines of the E and F series, and clearing after a confirmation.
- **Lean rendering**: only what changes is redrawn, needles and bars glide between samples.
- **Diesel and petrol pages**: DPF soot, ash and regeneration on diesels, with lambda before the filter on 26 diesel
  control units; ignition advance, lambda, throttle, wastegate, rail and low-pressure fuel on petrol engines.
- **Charts** of any three signals over five minutes.
- **Tests**: acceleration times on every engine; **engine check** and **pull recorder** on engines that give the values they need.
- **Warnings** for coolant, oil, tyres, battery and DPF, with limits of your own if you like, session peaks, CSV logging with export to USB.
- **A Monitor tab you arrange yourself**, directly on the iDrive.
- **Your own screens**: design pages in the [screen editor](https://pyr097.github.io/cic-live-monitor/editor.html)
  and import them from the USB drive.
- **Live values are read-only.** The monitor never writes or codes anything. Only the Faults tab changes something in the car:
  it clears fault codes, and always asks first.
- English, Spanish, German, French, Italian, Dutch, Portuguese, Polish and Russian, following the CIC language or set by hand.

## What works on which engine

Not every engine control unit gives the same values. **What your engine cannot do is hidden**: you will not see its tab,
button, card or setting.

The engine control unit found is shown at the top right of the screen and in **Settings** (for example `DDE / D73N57B0`).

| Group | Engine control units |
| --- | --- |
| **A** Diesel N47 / N57, E series | D70N47, D71N47, D72N47B0, D73N47, D73N57B0, C0 and D0 |
| **B** Diesel, F series | D70BX7, D72N47A0, D73N57A0 and E0, D75BX7, D83BX7C0 |
| **C** Older diesel M57 / M47 | DDE50K47, D50, D51, D60, D62, D63 |
| **D** Petrol, F series type | MEVD172x, N55 ALP, N63TU, S55, S63TU, MSD85L6 and YL6, MSD87, MSV90, DME BX8, DME8FF |
| **E** Petrol, E series type | MSD80, MSD81, MSD85, MSV70 and 80, MEV, MEVD17, ME9, ME17, N73, MSS, N62 |

| Feature | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Live, Monitor, Charts, Faults, acceleration times | yes | yes | yes | yes | yes |
| DPF tab | yes | yes | most | no (Petrol tab) | no (Petrol tab) |
| DPF history and DPF pop-up | yes | yes | 8 of 19 | no | no |
| Intake and EGR page | 8 of 11 | yes | no | no | no |
| Engine check | yes | yes | 7 of 19 | **no** | **no** |
| Pull recorder | yes | yes | **no** | turbo engines | turbo engines |
| Cylinder corrections | yes | yes | 16 of 19 | no | no |
| Oil temperature and oil pop-ups | yes | yes | 7 of 19 | yes | 18 of 33 |
| Oil pressure | 3 of 11 | 5 of 6 | no | 15 of 19 | 8 of 33 |
| Torque and power | yes | yes | 11 of 19 | yes | 18 of 33 |
| Boost | yes | yes | yes | yes | 15 of 33 |
| Lambda | yes | yes | 10 of 19 | yes | 27 of 33 |
| Battery voltage | yes | yes | yes | yes | 32 of 33 |
| Battery current | yes | yes | 8 of 19 | 13 of 19 | 9 of 33 |
| Battery temperature | yes | yes | 8 of 19 | yes | 11 of 33 |
| Charging target | yes | yes | no | 10 of 19 | 8 of 33 |
| Alternator current | yes | yes | 7 of 19 | 18 of 19 | 15 of 33 |
| Alternator load (own screens) | yes | yes | 17 of 19 | 5 of 19 | 9 of 33 |
| Fault descriptions in English | yes | yes | yes | yes | yes |

The app is tested in a **BMW E92 330d from 2010** with CIC HIGH: N57 engine, control unit `D73N57B0` (group A). For the other groups the values were taken from BMW's own
files for each control unit and checked on a PC against BMW's own calculation, but **not in a car of each group.** Owners of the original have reported
working values on the N52, N54, N55, N62, M57 and N57.

## Battery and charging

On the Monitor tab: **Battery** (voltage), **Battery current**, **Battery temperature** and **Charging target** (the voltage the
engine control unit asks of the alternator) and **Alternator current**.

| Value | Engine control units |
| --- | --- |
| Voltage | all but EDME82 (87 of 88) |
| Current, temperature, charging target | see the table above |

- The voltage is the one the engine control unit measures. Current and temperature come from the battery sensor (IBS).
- If you have arranged the Monitor tab yourself, add them with **Edit**.
- If your control unit refuses a value, its card disappears after a few attempts.
- A positive battery current means the battery is charging, a negative one that it is discharging.
- There is no battery health figure.

## Live layouts

Move the controller up or down on the Live tab to switch layouts, or use **Settings > Layout**. A clean install starts on **Gauges**, and the choice is remembered,
one for normal driving and [one for Sport](#colours).
Engines without boost, torque or oil temperature show other signals they do have in their place.

**Power and torque** start with a scale up to 300 hp (240 kW) and 600 Nm (440 lb-ft). When the engine goes past the end for a moment, the
scale changes to the next one: 400, 500, 600 and up to 1000 hp, 800 and 1000 Nm. It is kept for each engine control unit, on every
layout. A scale you set yourself in the screen editor stays as it is.

| Gauges | Digital |
| --- | --- |
| ![Gauges layout](docs/images/drive-gauges.png) | ![Digital layout with shift lights](docs/images/drive-digital.png) |
| **Bars** | **Overview** |
| ![Bars layout](docs/images/drive-bars.png) | ![Overview layout](docs/images/overview.png) |
| **G series** | **Sport** |
| ![G series layout](docs/images/drive-g-series.png) | ![Sport layout with the gear](docs/images/drive-sport.png) |

The shift lights on Digital go from red to white with engine speed. The RPM scale follows the engine: diesel or
petrol.

The temperatures of oil and coolant have the same colours on every page:

| | Blue: still cold | White | Red: too hot |
| --- | --- | --- | --- |
| Coolant, diesel | up to 79 °C | 80 to 109 °C | from 110 °C |
| Oil, diesel | up to 74 °C | 75 to 124 °C | from 125 °C |
| Coolant, petrol | up to 79 °C | 80 to 116 °C | from 117 °C |
| Oil, petrol | up to 74 °C | 75 to 147 °C | from 148 °C |

The petrol limits are those at which BMW's training manuals say these engines begin to protect themselves (coolant 117 °C, oil 148 to
150 °C). The diesels run cooler. No BMW figure was found for them, so theirs are guide values from what owners report: coolant 88 to
92 °C as usual, about 100 °C under load or while the DPF cleans itself, and reduced power at 115 °C; oil about 100 °C, and 120 to 125 °C
only on mountain roads and race tracks. A limit of your own under **Settings > Warning limits** takes their place.

![Bars layout with a cold engine](docs/images/cold-oil.png)

### Sport

On cars with an automatic gearbox, moving the lever to **D/S** starts the [Sport mode](#colours): everything turns red, and the Live tab shows the layout of that mode, which is
Sport until you choose another. Moving it back to **D** returns to blue and the layout you had. The Sport layout itself can be chosen in both modes.

- Between the dials: the gear, **D**, **D/S** or **M**, RPM, boost and the temperature of the gearbox oil. **Converter locked** shows
  when the converter of the gearbox no longer slips.
- The gear and D/S need a six-speed automatic of the E series with a GS19B or GS19D control unit. Other E series automatics are left alone.
- F series with the eight-speed automatic: gear and oil temperature, but D/S is not recognised, so the app stays blue on Auto.
- Oil pressure, in the G series layout too, on [engines that give it](#what-works-on-which-engine), once the sensor has shown some.
- The gearbox oil is blue below 60 °C. Above 125 °C a warning appears on every Live layout. BMW gives 74 to 90 °C as usual for a warm gearbox and stores a
  fault at 145; 125 is a guide value of this app.
- Manual gearboxes, or a gearbox that does not answer: RPM stands in place of the gear.

**Monitor > Tests > Gearbox** shows the time in each gear, the number of gear changes, the slip of the converter, and the current and highest oil
temperature. It counts while the Live tab or this page is open, and starts again when you open the monitor anew or press **Start over**. The gear is asked
one to three times a second, so very quick changes can be missed, and on the E series the slip comes in steps of 32 rpm.

![Gearbox page](docs/images/gearbox.png)

The meaning of the answers comes from BMW's own files and was tested with a simulated gearbox. What a real gearbox answers in P, R, N, D, D/S and M
is written to the plugin log, in lines that start with `gearbox:`.

### Overview

RPM and speed are at the top right. The boxes show oil, coolant, fuel pressure, boost, intake air and battery. On diesels the fuel
pressure is that of the rail, on petrol engines the low side where the engine gives it. **Oil pressure takes its place** on engines that
measure it, as soon as there is some. The control unit has a number for it also in cars without the sensor, which then stays at 0:
those keep the fuel pressure, and after 8 seconds with the engine running the oil pressure leaves the Monitor tab too. The oil lamp of the car is what counts.

![Overview of a petrol engine with oil pressure](docs/images/overview-petrol.png)

Beside the wheels are the tyres, on cars that measure them:

- **Cars with tyre pressure sensors (RDC)**, E and F series: pressure and temperature.
- **Other cars**, also those that only warn of a flat tyre: torque, power, the distance since the last DPF cleaning and the exhaust
  temperature; on petrol engines throttle and ignition in place of the last two.

A value your engine does not give is replaced by another one.

| DPF cleaning itself | Too hot |
| --- | --- |
| ![The filter and the exhaust drawn on the car](docs/images/overview-cleaning.png) | ![Red bonnet and red coolant temperature](docs/images/overview-hot.png) |

### G-force

![G-force layout](docs/images/g-force.png)

The dot goes where the car pushes you: up when braking, to the right in a left bend. The rings are 0.8 and 1.2 g. Beside the car is the speed of each
wheel, and on the right the steering angle, the brake pressure and the highest value of the session in each direction. A value counts as the highest
once two in a row reach it, so a pothole does not. **Settings > Reset session peaks** clears them.

- **E series**: everything comes from the stability control (DSC). The first E60, E53 and E83 have no sensor for braking and accelerating: there it is worked
  out from the wheel speeds.
- **F series**: the accelerations and the steering come from the chassis management (ICM), the wheel speeds and the brake pressure from the DSC. A car
  without a value shows `--` in its place.
- The dot is red while there are values, and grey in the middle without.
- **No data** with a short code under the g-meter: the control unit did not answer, or refused. The app keeps asking. A photo of the code shows why.
- The car is only asked while this layout is in front, and only read.

The requests come from BMW's own files and were tested with simulated answers. What a real car answers is written to the plugin log, in lines
that start with `dynamics:`.

### Warnings

They appear at the top left of the Live tab, the most important first. **+1** means there is one more.

| Warning | When |
| --- | --- |
| Coolant too hot, Oil too hot | above the limit in the table or your own; shown above the tabs on the other pages too |
| Low tyre | 0.3 bar under the pressure the car was set to; where that is not known, under 1.8 bar or 0.3 bar less than the other wheel of the axle |
| Battery not charging | under 12 V with the engine running |
| DPF cleaning: keep driving | while a regeneration runs |

**The limits for tyres and battery are guide values, not BMW figures.** The warnings of the car itself come first.

## Pop-ups

The monitor keeps reading in the background and writes a line on the BMW screen when:

- a DPF regeneration starts, so that you keep driving, and when it finishes or is interrupted
- coolant or oil is [too hot](#live-layouts), or over the limit you set in **Settings** (boost is not watched in the background)
- the engine oil reaches 74 °C, once per drive, only when it started cold

Each of the three has its own switch under **Settings > Pop-ups**, red when on:

![Settings with the pop-up switches](docs/images/settings.png)

For pop-ups from the moment the car is switched on, open **Settings > CFW > Live Monitor** and
set **Start with the CIC** to **On** (needs the CFW fork). Without it, they work once you have opened the monitor.
The pop-ups are written in the language of the app, except in Russian: see [Languages](#languages).

While a pop-up is switched on, the monitor goes on asking the car with its screen closed, every 30 seconds once the car stops
answering. With all three off and CSV logging off, it stops reading shortly after you leave it.

## DPF history

Press while **History** is highlighted on the DPF tab. Regenerations are recorded while the monitor runs; one that it did
not see shows as **Not seen**, with its distance only. With the **DPF regeneration** pop-up switched off, the monitor does not
follow regenerations while its screen is closed.

| History button | History |
| --- | --- |
| ![History button on the DPF tab](docs/images/dpf-history-chip.png) | ![Past regenerations](docs/images/dpf-history.png) |

## Intake and EGR

On the **DPF** tab, go to **Intake and EGR**, next to **History**, and press. Press again or Back returns.

![Intake and EGR page](docs/images/intake-egr.png)

It follows the air through the engine: air flow, throttle, swirl flaps, turbo and exhaust, and below the way back through the EGR cooler and the EGR valve.
Under each flap is the value the engine asks for, and the white mark on its bar shows the same. It is there on most N47 and N57 and on the B37, B47 and B57 diesels ([table](#what-works-on-which-engine)).

- The page shows what the engine control unit reads. It does not judge whether the EGR is healthy: the valve and the swirl flaps move all the time, and how
  much depends on load and temperature.
- The temperature after the cooler is only there on engines with that sensor.

## Tests

On the Monitor tab move right from **Edit** to **Tests** and press. Turn or move to choose a card and press to open it; **Back** returns. The page has up to four cards; what your engine cannot do is left out.

![Tests page with acceleration, engine check, pull recorder and gearbox](docs/images/tests.png)

With pages of your own, the Tests page needs the standard Monitor page among them.

## Acceleration times

| Waiting | During a run |
| --- | --- |
| ![Best times of 0-100 and 100-200 km/h](docs/images/acceleration.png) | ![A run with its splits](docs/images/acceleration-run.png) |

- **0-100 km/h** starts by itself when the car drives off from standstill, **100-200 km/h** when it passes 100 km/h. With **Units** in
  miles they are 0-60 and 60-130 mph, with best times of their own.
- During a run the page shows the time on the way and how it compares with your best one. Lifting off ends it without a time.
- Times are taken **only while this page is open**.
- **Clear times** at the top deletes all of them; it asks for a second press.

The speed comes from the CIC, not from a measuring device: the page shows how often it arrives, and a time is only as exact as
that. Use it only where it is safe and legal, and do not look at the screen while driving.

## Engine check

![Engine check with its results and earlier checks](docs/images/engine-check.png)

1. Warm the engine up and stop the car with the engine idling.
2. On the Monitor tab, open **Tests > Engine check**.
3. Press **Run check**. It measures for 20 seconds. If something is not right for measuring (engine cold, not idling, car
   moving, DPF regenerating), the screen says so and waits.

| Item | Marked **Take a look** when |
| --- | --- |
| Injector corrections | any cylinder is more than 1.5 mg/cycle from zero |
| Rail pressure and boost at idle | more than 10 % away from the target |
| DPF back pressure at idle | above 15 hPa |
| Coolant | it fell below 70 °C after being warm, or a cold engine was still under 75 °C after 15 minutes |

**These are general guide limits, not BMW figures.** A result is a hint about where to look, not a diagnosis.

The coolant is followed while the monitor is reading, also with its screen closed as long as a pop-up is switched on. The
last checks are kept, and four are shown.

## Pull recorder

![Boost and rail pressure over a hard acceleration](docs/images/pull-recorder.png)

1. On the Monitor tab, open **Tests > Pull recorder**.
2. Press **Record**, then drive off and accelerate hard. Recording starts when the accelerator passes 80 % and ends after ten
   seconds, or a second after you lift off.
3. The curves show boost and rail pressure against their targets, with the peaks, the highest exhaust temperature and the
   engine speed range.

Do this only where it is safe and legal, and do not look at the screen while driving. How smooth the curves are depends on how
fast the engine ECU answers, which has not been measured in a car. A recording is kept until the monitor restarts.


## Pages

| Monitor (diesel) | Monitor (petrol) |
| --- | --- |
| ![Diesel engine values](docs/images/monitor.png) | ![Petrol engine values](docs/images/monitor-petrol.png) |
| **DPF** | **Petrol** |
| ![DPF regeneration](docs/images/dpf.png) | ![Ignition, lambda, throttle, wastegate and fuel pressure](docs/images/petrol.png) |
| **Charts** | **Settings** |
| ![Five-minute history](docs/images/charts.png) | ![Monitor settings](docs/images/settings.png) |
| **800 x 480 screens** | **US units** |
| ![Gauges on an 800 x 480 CIC](docs/images/drive-gauges-800.png) | ![Gauges with US units](docs/images/units-us.png) |

Only the pages and values the ECU provides are shown. Diesel engines get the **DPF** page, petrol
engines the **Petrol** page in the same place. The ECU found is shown at the top right and in **Settings**, and a short status
bar appears above the tabs only for alerts and while the engine does not answer.

## Arranging the Monitor tab

![Choosing and ordering the values of the Monitor tab](docs/images/monitor-edit.png)

1. On the Monitor tab, press while **Edit** is highlighted.
2. Highlight a value and press to pick it up, turn to move it, and press again to drop it.
3. To hide a value, move it past the last numbered one. Move it back among the numbered ones to show it again.
4. **Done** or Back saves. **Reset** brings back the original set.

Values of other pages, such as oil, coolant or RPM, can be added too, up to 20 in total.

## Fault codes

| Control units | Faults of one unit |
| --- | --- |
| ![List of control units with their number of faults](docs/images/faults-units.png) | ![Faults of the engine ECU](docs/images/faults-list.png) |
| **Stored data of a fault** | **Clearing** |
| ![Data stored when the fault occurred](docs/images/faults-detail.png) | ![Confirmation before clearing](docs/images/faults-confirm.png) |

**Automatic diagnosis** reads every control unit. Units with the most faults come first. Open a unit to see its faults, and a
fault to see the data stored with it, when the unit gives it and its format is known.

- **Clear all faults**, or the faults of one unit. The app asks first and saves a report before clearing. Do it with the car
  stopped and the ignition on. A fault that comes back at once is still present in the car.
- Live values pause while the car is being asked, and come back on their own.
- Stop the CSV log first: the two cannot run at the same time.
- Descriptions are in English for all control units. German names of CAN messages and signals stay, so that you can search for them,
  with their meaning in English next to most of them.

## Languages

| Italian | German |
| --- | --- |
| ![Settings in Italian](docs/images/language-italian.png) | ![Live tab in German](docs/images/language-german.png) |
| **Russian** | **Polish** |
| ![Live tab in Russian](docs/images/language-russian.png) | ![Settings in Polish](docs/images/language-polish.png) |
| **Portuguese** | **Dutch** |
| ![Live tab in Portuguese](docs/images/language-portuguese.png) | ![Settings in Dutch](docs/images/language-dutch.png) |

With **Settings > Language** on **Auto** the app follows the CIC, and uses English when the CIC is in a language it does not have.
Menus, pages, messages and pop-ups are translated. Names of control units (German) and fault descriptions (English) come from
the fault catalog and are the same in every language.
In Spanish, German, French and Italian, accented letters are written without the accent. Dutch, Portuguese, Polish and Russian have
all their letters.

The CIC draws the **pop-ups** with its own font, which may not have every letter:

- In **Polish** the pop-ups are written without the Polish accents.
- In **Russian** the pop-ups are in Russian when the CIC itself is in Russian, and in English on any other CIC.

## Your own screens

The [screen editor](https://pyr097.github.io/cic-live-monitor/editor.html) runs in the browser. Its preview is this fork's own
drawing code, so it shows the pages as the CIC draws them. Without a file of your own, the app keeps its standard screens.

![The screen editor](docs/images/editor.png)

The app reads which control unit the car has, whatever you chose in the editor. A box of your own page whose value that
control unit does not give stays in its place and says **Not available on this engine** (**Not available** in small boxes).
`--` means the value is expected but has not arrived.

![Own page on an engine without some of its values](docs/images/own-screen-unavailable.png)

The battery values can be put on your own screens too: the voltage on all but one engine, current, temperature and charging
target on those of the table. With an engine chosen, the editor offers only what it gives.

![Page made with the editor](docs/images/own-screen.png)

1. Choose your engine and a ready-made design, or start from a blank page. Only the values your engine gives are offered. You can
   also choose the exact control unit (for example D73N57B0); in the car its name is at the top right of the Monitor page.
2. Click a value to put it on the screen, or drag it there. Drag an element to move it and pull its edges to resize it. Alerts
   have their own tab. This fork has no BMW lists.
3. Press **Take to the car**. Chrome and Edge save the design straight to the USB drive; other browsers download a ZIP to extract
   to the root of the drive.
4. In the car, open **Live Monitor > Settings > Import screens from USB**. **Back to the standard screens** undoes it.

The file is plain text; [its format](docs/screens.md) is documented.

## Engine coverage

| Family | ECUs | Values |
| --- | --- | --- |
| N57 diesel | D73N57 A0 to E0 | 31 or 32: boost, rail, injection, cylinder corrections, full DPF |
| N47 / B37 / B47 diesel | D70 to D83 | 29 to 32, full DPF |
| M57 / M47 diesel | DDE 6 | 25 to 27, incl. cylinder corrections (smooth-running control) |
| M57 / M47 diesel | DDE 5 | 10 to 18 |
| N54 / N53 / N43 petrol | MSD80, MSD81 | 19 (N43: 17), incl. oil and rail pressure, ignition, lambda per bank, low-pressure fuel |
| N54 / N55 F series | MSD87, N55 | 20 to 23 |
| N20 / N13 / N63 / S55 / S63 | MEVD17, N63TU, S55, S63TU, MSD85 | 19 to 22 |
| N52 / N51 / N46 / N45 | MSV70/80/90, ME17, MEV17, MSS70 | 12 to 16 |
| S65 / S85 (M3, M5, M6) | MSS60, MS_S65 | 18 |
| Older petrol: N62, N73, N45, N46, M54 | ME9, MEV9, N62, N73, MS450 | 5 to 13, most of them 10 |

The full list is in the [ECU inventory](profiles/ef/inventario.csv) and the
[signal coverage](profiles/ef/coverage.json). Each [profile](profiles/ef) is a readable text file:
jobs, byte positions and scales. A profile placed in the app's data folder overrides the built-in one
for an exact ECU identity.

Cylinder corrections are the smooth-running quantity correction per physical cylinder, in mg per
stroke with sign, read as INPA and ISTA do. Two owners of an M57 saw them stay at zero.

Some control units are in different engines. The monitor finds out which one it is: the N47 with a control unit of the N57 shows four
cylinder corrections, and target boost and wastegate of the N54 appear with the first boost, because the N53, which has no turbo, gives the same name.

**Power** is worked out from the torque the engine control unit reports and the engine speed. It is the power at the engine, not at the
wheels. On the N43, N51, N52, N53, N54, N63, N74 and S54 that torque still contains the friction of the engine, so the monitor takes
it off. A tuned control unit reports the torque of its own map; a tuning box outside of it is not seen.

BMW gives the **throttle** in degrees on the N43, N51, N52, N53, N54, N63, N74, S54 and M54. The monitor shows % there too, with 90° as
fully open. On the V8 and V12 petrol engines intake pressure, rail pressure and throttle are those of the first bank.

## CSV log

With CSV logging on, every value the profile provides is written to a session file, and **Export logs
to USB** copies the sessions to `CFW_DATA/n57-monitor/` on the stick. Columns: `time_ms,signal,value,unit,source,quality`.
`signal` is the index below; an empty value with quality 0 means no valid reading at that moment.
Rows with `error` in place of the signal say why the engine did not give a value: `NRC` and the code of its refusal,
`no reply`, `bad reply` or `failed`, followed by the request.

The log goes on after leaving the app and while the camera or the PDC is on the screen. It ends when it is turned off, or after
5 minutes without values from the engine.

While the log is on, rows with `lat`, `lon` and `speed` in place of the signal give the position of the car in degrees and its
speed in km/h, as the CIC reports them.

> **The log contains where the car has been.** Before sharing one, for example in an issue, remove the position: the analyzer
> has the button **Download CSV without position**.

The [CSV analyzer](https://pyr097.github.io/cic-live-monitor/analyzer.html) opens these files in the browser, without
uploading them: charts, map, acceleration runs and a report of unusual values. The map loads its images from OpenStreetMap,
which therefore sees the area of the route.

| Index | Value | Index | Value |
| --- | --- | --- | --- |
| 0 | RPM | 18 | Distance since regeneration |
| 1 | Coolant | 19 | Accelerator pedal |
| 2 | Oil | 20 to 25 | Cylinder corrections 1 to 6 |
| 3 | Intake manifold absolute pressure | 26 | Ignition advance |
| 4 | Atmospheric pressure | 27, 28 | Lambda bank 1, bank 2 |
| 5 | Engine torque | 29 | Throttle |
| 6 | Boost target (absolute) | 30 | Wastegate |
| 7, 8 | Rail pressure, rail target | 31 | Low-pressure fuel |
| 9 | Intake air temperature | 32 | Boost (relative, derived) |
| 10 | Air mass flow | 33 | Estimated power (derived) |
| 11 | Injection quantity | 34 | DPF pressure drop, filtered (CSV only) |
| 12, 13 | Exhaust temperature, DPF inlet temperature | 35 | DPF pressure drop, uncorrected (CSV only) |
| 14 | DPF pressure drop (corrected, as INPA/ISTA) | 36 | Battery voltage |
| 15, 16 | Soot mass, ash mass | 37 | Battery current |
| 17 | Regeneration active | 38, 39 | Battery temperature, charging target |
| | | 40 | Oil pressure |
| | | 41 | Engine friction (CSV only) |
| 43, 44 | Alternator current, load | 45, 46 | EGR valve, target |
| 47, 48 | Intake throttle, target | 49, 50 | Swirl flaps, target |
| 51, 52 | Turbo vanes, target | 53 | Temperature after the EGR cooler |

Values 34, 35 and 41 never appear on screen; 34 and 35 are read only while logging. The torque (5) is without the friction (41). Pressures are in hPa
(1 hPa = 1 mbar).

## More for your CIC

| xDrive | CFW, the app manager |
| --- | --- |
| [![xDrive: main page](https://raw.githubusercontent.com/pyr097/cic-xdrive/main/docs/images/main.png)](https://github.com/pyr097/cic-xdrive) | [![CFW: the app manager with the installed apps](https://raw.githubusercontent.com/pyr097/cic-plugin-framework/main/docs/images/manager-installed.png)](https://github.com/pyr097/cic-plugin-framework) |

- **[xDrive](https://github.com/pyr097/cic-xdrive)**: switches xDrive off and on, watches the transfer case and clears DSC faults.
- **[CFW](https://github.com/pyr097/cic-plugin-framework)**: the app manager that Live Monitor and xDrive run on. It installs, updates and removes the apps on the CIC.
- **[Android Auto](https://github.com/pyr097/bmw-cic-androidauto)** and **[CarPlay](https://github.com/pyr097/bmw-cic-mmi)**, by cable or wireless. Each needs a stick of its own, apart from CFW.

**[USB Suite](https://github.com/pyr097/bmw-cic-usb-suite)**, a Windows app, makes the stick for any of these projects, always with the latest versions.

## Installation

> [!IMPORTANT]
> Live Monitor 0.9.7 Release 10 requires the latest version of CFW: **[latest CFW](https://github.com/pyr097/cic-plugin-framework/releases/latest)**. `REMOTE_HMI` must be active.

### Recommended: BMW CIC USB Suite

[BMW CIC USB Suite](https://github.com/pyr097/bmw-cic-usb-suite) is a free app for Windows 10 and 11 that makes the stick for you, always with the latest
version. Nothing to extract, and nothing to install on the PC.

[![USB Suite: CFW with Live Monitor and xDrive](https://raw.githubusercontent.com/pyr097/bmw-cic-usb-suite/main/docs/images/install.png)](https://github.com/pyr097/bmw-cic-usb-suite)

1. **[Download BMW-CIC-USB-Suite.exe](https://github.com/pyr097/bmw-cic-usb-suite/releases/latest/download/BMW-CIC-USB-Suite.exe)** and open it. If Windows says it protected your PC, press
   **More info > Run anyway**: the app is not signed.
2. Choose **CFW + Plugins** and leave **Live Monitor** on. CFW is always included. Turn **xDrive** off if your car does not have it.
3. Insert a USB stick, tick the red box and press **Erase and make stick**. **Everything on the stick is erased.**
4. With the CIC fully started, insert the stick and leave it in until the CIC restarts by itself. Then open **Vehicle information > Live Monitor**.

To remove only Live Monitor, use **Settings > CFW** in the car. The **Uninstall** tab of the app removes CFW with all its apps.

### By hand, with the ZIP

1. Install the **[latest CFW](https://github.com/pyr097/cic-plugin-framework/releases/latest)** first, also if the car has an older one: follow
   [its steps](https://github.com/pyr097/cic-plugin-framework#readme).
2. Extract the ZIP of the [latest release](https://github.com/pyr097/cic-live-monitor/releases/latest) to the root of a FAT32 USB stick and insert it with the CIC running.
3. Open **Settings > CFW** and install **Live Monitor**. It replaces the original BMW CIC Live
   Monitor, because both use the same app id.
   An earlier version of this fork or of the original is **updated automatically** to 0.9.7.10 when the stick is inserted;
   settings and data are kept.
4. Restart the CIC so that the menu shows the new name, then open **Vehicle information > Live Monitor**.

### Good to know

After leaving with Back, the entry shows one row, **Live Monitor**. Press it to open the monitor again.

## iDrive controls

| Action | Control |
| --- | --- |
| Change page | Move left or right, or turn. On the Monitor tab, moving right goes to **Tests** first |
| Change the Live layout | Move up or down on the Live tab |
| Open the DPF history, or Intake and EGR | Press on **History** or **Intake and EGR** on the DPF tab |
| Open acceleration times, engine check, pull recorder or gearbox | On the Monitor tab move right to **Tests** and press; turn or move to a card and press |
| Browse values | Move up or down on the other pages |
| Arrange the Monitor tab | Press on **Edit** |
| Change the chart signals | Press on **Change lines** on the Charts tab |
| Enter the fault list | Press on the Faults tab; turn or move to browse, Back to go up a level |
| Open a value in detail (peak, source) | Press |
| Assign a value to a chart slot | In detail: left picks the slot, right assigns |
| Close a detail or exit | Back |

## Colours

The app has two modes. **Settings > Red style** says when it changes between them, on every page:

- **Auto (D/S)**: red while the lever of the automatic gearbox is at D/S, otherwise blue.
- **On**: always red. **Off**: always blue.


| | Normal | Sport |
| --- | --- | --- |
| With **Auto** | always, except in D/S | the lever is at **D/S** |
| Colours | blue, on every layout and page | black and red, on every layout and page, Settings too |
| Layouts | all seven | all seven |
| The layout you choose | is kept for normal driving | is kept for Sport |

A layout is always chosen for the mode you are in, on the Live tab or in Settings. While something is measured (acceleration times, pull recorder, engine
check) and on the Faults tab the mode stays as it was, so that the engine gets all the time.
Cars with a manual gearbox, and gearboxes [that do not tell D/S](#sport), stay blue on Auto: choose **On** for red.

![Overview layout in red](docs/images/overview-red.png)

Temperatures that are too high stay red and cold ones blue in both modes. The pop-ups on the BMW screens are drawn by the CIC and keep its look.

## Settings

| Section | Settings |
| --- | --- |
| Display | Power in kW, PS or hp, units, Live layout of the mode you are in, red style (auto, on, off), language |
| Pop-ups | DPF regeneration, engine oil warm, coolant or oil too hot: each on or off |
| Warning limits | Coolant, oil and boost: left or right to change. All the way down: **Usual** (diesel: 109 °C coolant, 124 °C oil; petrol: 116 and 147 °C), for boost **Off** |
| Logging | CSV log, export logs to USB, reset session peaks |
| Engine and screens | Primary or secondary ECU on dual-controller engines, import screens from USB, back to the standard screens |

Move up or down to choose and press to change. A choice saved by an earlier version is kept: if you see hp after updating,
change **Power** once.

**Units as set in the car** follows the units of the BMW settings: °C or °F, bar, kPa or psi, km or miles. Torque is in lb-ft when
the car is set to miles. The 2009 CICs do not tell their apps the units: choose metric or US there. The CSV log and the numbers in
the screens file are always in °C, bar, hPa, Nm, km and kW.

## How it works

<p align="center"><img src="docs/images/moip-route.svg" width="90%" alt="Route from the monitor through the CIC diagnosis service to the engine ECU"></p>

The monitor talks to the engine ECU through CFW's shared diagnosis service, which uses the CIC's own
diagnosis route over the car's buses and serves every app through one connection. KWP engine ECUs are
identified with `1A 80`, UDS engine ECUs with `22 F150`. It reads the values on screen, plus the few
the pop-ups and the engine check need, so the visible page refreshes as fast as the ECU answers. The app runs in a process of its
own, apart from the BMW interface, and draws with the LVGL of CFW.

More detail:

- [Architecture](docs/architecture.md): threads, messages, data model, rendering
- [Diagnosis and profiles](docs/diagnosis.md): route, jobs, profile format, generating profiles
- [The screens file](docs/screens.md): format of your own pages
- [Building and packaging](docs/building.md)
- [Changelog](docs/CHANGELOG.md)

## License

The original software is available under the [PolyForm Noncommercial License 1.0.0](LICENSE.md).
You may use, modify and share it for noncommercial purposes under those terms.
For commercial use, including sales, paid installations and bundling with a paid product
or service, contact [josemalm32](https://github.com/josemalm32) for a separate license.

See [NOTICE.md](NOTICE.md) for the required attribution and third-party terms. This fork is distributed under the same license.

## Credits

- Original project: [cic-live-monitor](https://github.com/josemalm32/cic-live-monitor) by
  [josemalm32](https://github.com/josemalm32).
- The Faults tab uses the code and the fault catalog of
  [BMW Diagnostics](https://github.com/josemalm32/cic-bmw-diagnostics), also by josemalm32.
- The app runs on [CFW](https://github.com/pyr097/cic-plugin-framework), also by josemalm32.
- How to ask for the tyre values: [bmw-cic-suite](https://github.com/kvachakhia/bmw-cic-suite) by kvachakhia (F series) and
  [bmw-cic-tpms](https://github.com/mr-perfekt/bmw-cic-tpms) by mr-perfekt (E series).
