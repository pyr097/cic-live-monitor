# Planned

Ideas for later releases, with what was found in BMW's files so far. What is already in the app is marked as such.

## Gearbox

The Sport layout, the switch by the lever, the gear, the converter and the oil temperature are in the app (see `docs/architecture.md`). Left to do:

- Check with the log of a car what GS19B and GS19D answer in P, R, N, D, D/S and M.
- The highest values of a drive in Sport, shown for a moment when leaving it.
- Warnings for gearbox oil that is too hot or still cold.
- A page with the time in each gear, shifts, slip and highest oil temperature.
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

- About 3,850 codes of BMW's newer files are not in the lists, most of them of DME_BX8, N73H, MEVD1724, S55, MSD80, MEVD172Y, S63TU and N63TU. D83BX7C0
  and DME8FF have no list at all.
- The data saved with a fault (distance, engine speed and so on) for the petrol engines and the F series.
