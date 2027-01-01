# Planned

Ideas for later releases, with what was found in BMW's files so far. Nothing here is in the app yet.

## Sport position of the gearbox

- Open another layout when the lever goes to D/S, and the one before when it goes back; with a setting to turn it off, and never over
  Settings, Faults or a test in progress.
- Current gear and oil temperature of the gearbox as new values.
- E series with GS19B and GS19D, gearbox at address `18`, all read-only: `21 17` lever (`05` D, `06` N, `07` R, `1F` D/S, `20` M-, `21` M+), `21 19` shift
  program (`02` S, `03` XS, `08` Steptronic), `21 0A` gear (1 to 6, `07` R), `21 01` oil temperature. What a car answers in D/S has not been seen.
- Still to look at: F series, dual-clutch gearboxes.
- What was agreed: a Sport layout in black and red with the gear, a rev scale, power, torque, boost and gearbox oil; it can also be picked by hand, and a
  change by hand holds until the next move of the lever. Edges flash at the shift point. A short red sweep when it opens.
- Look of Sport: two round dials (power; engine speed with the gear inside), torque, boost and gearbox oil between them.
- Normal mode: the Gauges layout gets the same round dials in its own colours, and a new layout called **G series** has two angular scales (engine speed,
  boost) with power, torque, oil and coolant between them. The highest value stands in the gap at the bottom of the dial, between the inner and the outer circle.
- Highest values stay visible on every layout, not only on Sport. Extra for Sport: the highest values of this sport drive when leaving it.
- Also: M1 to M6, converter lamp, warnings for gearbox oil too hot or still cold, and a page with time in each gear, shifts, slip and highest oil
  temperature.
- Petrol cars with a Sport button: many engine units report it (`B_pedsport`). No such value was found for the diesels.
- Order: mockups; a build that only records what the gearbox answers in P, R, N, D, D/S and M; the layout and the switching; the rest.

Two projects to look at when this starts:

- [Gearbox Monitor](https://github.com/robfenlon/cic-gearbox-monitor) by robfenlon, for the ZF 8HP: time in each gear, count of gear changes,
  converter slip (engine minus turbine speed), highest oil temperature. Its requests (`22 DAxx` at address `18`: `DA27` lever, `DA2E` gear, `DA2A`
  speeds, `DA22` converter lock-up, `DA12` oil temperature) are a start for the F series; the 6-speed gearboxes of the E series need their own.
- [BMW Sport Core xDrive](https://github.com/trayracord1-dotcom/BMW-Sport-Core-xDrive) by trayracord1-dotcom: a converter lamp (locked, regulating, open)
  from the signal `WK` of the GS19D `0204/534C`. Packages only, no source.

## Fault codes

- About 3,850 codes of BMW's newer files are not in the lists, most of them of DME_BX8, N73H, MEVD1724, S55, MSD80, MEVD172Y, S63TU and N63TU. D83BX7C0
  and DME8FF have no list at all.
- The data saved with a fault (distance, engine speed and so on) for the petrol engines and the F series.
