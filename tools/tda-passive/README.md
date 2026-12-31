# Passive TeleServices test on the CIC High

Extract the folder `tda-passive` to the root of the USB stick. With the car parked, run this in the QNX console:

    /bin/ksh /fs/usb0/tda-passive/tda.sh > /fs/usb0/TDA.LOG

This is not an installer. Only the redirection writes to the USB stick. The script reads the coding block and the sloginfo history. It
does not start TeleServices or send any diagnosis. The file `ref80.bin` holds 80 reference bytes; it is not written to the EEPROM.

- `group` is the selector of Second for functional requests. `unknown` covers a missing reading, an incompatible tool or an undetermined value.
- `LogDev CONNECTED` and `DISCONNECTED` are past events. They do not tell who the current owner is.
- `TDA instance` is the selection of the client. `TAS=0` means that the client did not turn TAS on in that operation.
- `TDA response target 12` is a trace of the client. It proves neither its physical origin nor a link with our plugin.
- `slog_completed=1` means that the command ended correctly. Without matches the result is still inconclusive.

Run it after a normal start. Keep `TDA.LOG` with the logs of the same start. Do not use the identification option of the plugin to
produce supposed traces of the TDA client. The HSFZ route is independent.

### Ordered passive capture of MOST and TDA

Extract `out/tda-timeline.zip` to the root of the USB stick. With the car parked, run it in QNX after the start, and again after normal
TeleServices activity, in the same session.

    /bin/ksh /fs/usb0/tda-passive/timeline.sh > /fs/usb0/TDA_INICIO.LOG
    /bin/ksh /fs/usb0/tda-passive/timeline.sh > /fs/usb0/TDA_DESPUES.LOG

Each file sums up the sloginfo history that is available. The numbers are line positions within each capture. Histories can overlap or
rotate, so do not subtract positions between files. `f2_connected` is a past event. `f2_selected_tas0` is a selection of the client.
`request_target_12` comes from the request. No mark by itself proves delivery on CAN or an answer of the DDE. If `slog_completed` is missing
or 0, the reading is incomplete. No matches is inconclusive. No diagnosis is started. Not yet tested on a CIC.
