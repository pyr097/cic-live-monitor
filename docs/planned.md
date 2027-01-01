# Planned

Ideas for later releases, with what was found in BMW's files so far. What is already in the app is marked as such.

## Gearbox

The Sport layout, the switch by the lever, the gear, the converter, the oil temperature with its warning, the Gearbox page and the highest values of a drive in D/S are in the app (see `docs/architecture.md`). Left to do:

- Check with the log of a car what GS19B and GS19D answer in P, R, N, D, D/S and M.
- Edges that flash at the shift point.
- Dual-clutch gearboxes, GS19, GS19A, GS19C and GS1912, and D/S on the F series.
- Petrol cars with a Sport button: many engine units report it (`B_pedsport`); the gearbox unit has a bit for it, which is used. No such
  value was found for the diesels.
- Yellow is only for the highest values on the dials of Gauges and Sport, not for other layouts.

Two projects to look at:

- [Gearbox Monitor](https://github.com/robfenlon/cic-gearbox-monitor) by robfenlon, for the ZF 8HP: time in each gear, count of gear changes,
  converter slip (engine minus turbine speed), highest oil temperature. Its requests (`22 DAxx` at address `18`: `DA27` lever, `DA2E` gear, `DA2A`
  speeds, `DA22` converter lock-up, `DA12` oil temperature) are a start for the F series; the 6-speed gearboxes of the E series need their own.
- [BMW Sport Core xDrive](https://github.com/trayracord1-dotcom/BMW-Sport-Core-xDrive) by trayracord1-dotcom: a converter lamp (locked, regulating, open)
  from the signal `WK` of the GS19D `0204/534C`. Packages only, no source.

## Fault codes

- Some names of stored values are still in German, where no translation was certain.
- Values made of several bits are shown as they are (hex), without the text BMW has for them.
- F series control units other than the engine: names and units of their stored values.
