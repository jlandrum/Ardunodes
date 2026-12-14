# Ardunodes

Arduino UNO R4 WiFi firmware for a node-programmed device. A Rete.js editor
compiles the graph to compact bytecode (jumps, button variables, matrix and
Modulino ops). The board interprets that program each tick. The current
firmware also has a device shell, a drawing demo, phone Wi-Fi setup, and a
kid home page that loads the editor JS from a configurable URL.

## Device behavior

- Boot to Home with Wi-Fi connection status / IP address.
- Load the previous app, open the drawing demo, or open Settings.
- Settings runs four-target touch calibration without loading an app. Hold
  each red target until green, release, and repeat. Calibration saves
  automatically to EEPROM and survives power loss. USB `cancel` or a
  two-minute timeout retains the previous calibration.
- The integrated 12x8 LED matrix shows an encoded IP pattern whenever no app
  is running, including Home, Settings, and calibration. Settings can switch
  to scrolling `IP <address>` text. Without a connection
  it scrolls `NO WIFI`. The matrix clears while an app runs.
- Boot always returns to Home; apps do not auto-start.
- HOME stops the drawing app. The previous app selection survives reboot.

The editor graph compiles to compact bytecode, not a kid-readable script.
A Button wired to Lights is the same idea as:

```
BTN "Go" $1
WHILE 1
ON $1 DO
FILL 1
END
END
```

On the device that becomes declarations plus jumps (`JZ` / `JMP`), pixel ops
(`MTX`, `FILL`), and Modulino ops (`BEEP`, `PIX`, `VIB`). The editor has a
graph canvas plus a Controls panel for live `BTN` widgets. Those widgets also
show on `GET /` and the touch screen while a program is running.

The first app is the built-in drawing demo. “Load previous app” currently
reloads that app, with a fresh canvas.

## Hardware and modules

The tested external screen is a DIYables 3.5-inch 480x320 landscape touch
shield using HX8357D. Display and calibrated touch were visually confirmed
on this unit. Factory defaults preserve its measured calibration:
`setTouchCalibration(204, 904, 943, 190)`.

`firmware/Ardunodes/Screen.h` defines the hardware-independent rendering,
touch, and optional calibration interface. `Screen.cpp` implements the
DIYables adapter and a no-op adapter for headless operation. Drivers expose
raw touch coordinates in the current display orientation; the shell computes
edge calibration and the driver translates it into its hardware API.
Future drivers implement this interface; new controller libraries stay in
that adapter. The current shell layout targets a 480x320 display.

Screen selection is at build time, not automatic hardware detection:

```sh
scripts/build.sh screen      # ARDUNODES_SCREEN=1: DIYables HX8357D
scripts/build.sh headless    # ARDUNODES_SCREEN=0: no external display libraries
```

Use the headless build when the shield is absent. The display is optional: the
same actions are on the board's web page and CORS API. Both builds retain
Wi-Fi, EEPROM settings, serial commands, app lifecycle, idle LED-matrix
status, and HTTP control.
A non-touch screen can implement `touch()` as false; USB commands remain
available. `Application.h` defines the app lifecycle separately from the shell.

## Wi-Fi setup

On first boot with no saved network, the board becomes an open hotspot named
`Ardunodes`. Join it from a phone, then open `http://192.168.4.1`. Enter the
home network name and password. The board saves them in RA4M1 EEPROM, leaves
the hotspot, and joins that network. Home and the LED matrix then show the
LAN IP. Settings can start the hotspot again or forget the saved network.
The drawing demo works with no Wi-Fi.

USB still works if you already have a serial connection:

```sh
python3 scripts/device.py wifi
python3 scripts/device.py status
python3 scripts/device.py setup
python3 scripts/device.py editor http://192.168.1.10:8765
```

The helper prompts for SSID and a hidden password; credentials are not put
in command-line arguments, source files, or console responses. They are stored
in the RA4M1's EEPROM without encryption. The ESP32-S3 handles networking
and its firmware also enables persistent Wi-Fi configuration. The extra
settings copy supports the WiFiS3 startup API, which requires credentials.
`wifi-clear` clears our copy and starts the setup hotspot; it does not erase
the ESP32's internal saved configuration. The board retries a disconnected
network every 30 seconds while idle. Connection attempts can pause the UI
briefly (the WiFiS3 connection wait is set to one second); new attempts are
paused during calibration and app execution.

The kid home page is `GET /`. **Make programs** opens `/editor` on the board’s
own origin. That page loads `ardunodes-editor.js` and `editor.css` from a
configurable pack URL (EEPROM `editorUrl`). The editor then `fetch`es `/api/*`
same-origin, so a hosted **https://** GitHub Pages pack works from the board’s
**http://** page. Use the computer’s LAN address for local files, not
`localhost` (a phone cannot see your laptop’s localhost).

```sh
python3 scripts/editor_server.py
python3 scripts/device.py editor http://YOUR.LAN.IP:8765
```

GitHub Pages later: put `editor/` at the repo root (or `/docs`) and save
`https://you.github.io/your-repo` as the editor URL.

Endpoints:

- `GET /` — kid home (Draw, Make programs, Wi-Fi)
- `GET /editor` — board shell that loads the remote pack
- `OPTIONS *` — CORS preflight
- `GET /api/status` — JSON device status (no password)
- `POST /api/command` — same commands as USB (`demo`, `load`, `stop`,
  `setup`, `wifi-clear`, `matrix-code`, `matrix-text`, …)
- `POST /api/wifi` — form or JSON `{ssid, password}`
- `POST /api/editor` — form or JSON `{url}` for the pack base URL
- `POST /api/message` — program JSON. Rete sends `{kind:"asm", hex:"…"}`
  bytecode. `BTN` declarations become buttons on `GET /` and the touch
  screen while the program runs. `POST /api/input` `{id}` pulses that
  button variable.
- `GET /api/status` — JSON including `running`, `ui` widgets, `out`, `matrix`
- `GET /api/message` — same JSON as `/api/status`

Other USB commands:

```sh
python3 scripts/device.py demo
python3 scripts/device.py stop
python3 scripts/device.py load
python3 scripts/device.py calibrate
python3 scripts/device.py cancel
python3 scripts/device.py wifi-clear
python3 scripts/device.py setup
```

Specify `--port /dev/cu.usbmodem...` if multiple devices are connected.
Serial Monitor also works at 115200 baud with newline-terminated commands.
Wi-Fi syntax is `wifi SSID<TAB>PASSWORD` (a literal tab). Empty password selects
an open network. `status` never reveals the password.

## Build and upload

Requires Arduino UNO R4 core `arduino:renesas_uno` 1.6.0 (installed here), and
these libraries in ignored `libraries/` or installed through Library Manager:

- DIYables TFT Touch Shield 2.2.1 (screen build only)
- Adafruit GFX Library 2.0.1 (screen build only)
- Adafruit BusIO 1.17.4 (screen build only)

The scripts use Arduino IDE's bundled CLI on this Mac. Set `ARDUINO_CLI` to
another CLI path if needed. Build output stays in ignored `build/`.

```sh
scripts/build.sh screen
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" upload \
  --fqbn arduino:renesas_uno:unor4wifi --port /dev/cu.usbmodem90DA726BDC382 \
  --input-dir build/screen
```

For headless firmware, use `scripts/build.sh headless` and upload from
`build/headless`. Settings share a versioned EEPROM record with a checksum;
invalid records fall back to defaults. Writes occur on settings changes,
calibration completion, and first app selection, not on every loop.

## Validation

```sh
scripts/test.sh
```

Host checks cover settings persistence, corrupted-record recovery, reversed
raw touch axes, inset-to-edge calibration, degenerate calibration rejection,
HTTP form/JSON Wi-Fi parsing, and isolating the LCD write bus during
shared-pin touch reads.
Both firmware variants are compiled for the actual UNO R4 WiFi target.
Physical checks: home navigation, draw/clear/home, previous app after reboot,
calibration after reboot, and IP scrolling with and without the external shield.

The earlier standalone experiments remain in `firmware/ScreenDemo` and
`firmware/TouchCalibration` for hardware troubleshooting.

Manufacturer reference: https://github.com/DIYables/DIYables_TFT_Touch_Shield

The DIYables adapter deselects the LCD during touch sampling and restores
WR/CD/RD to idle before graphics writes. This guards against touch scans
being interpreted as display commands (such as color inversion).

The firmware IP encoder format is specified in
[docs/matrix-ip-code.md](docs/matrix-ip-code.md). The camera/manual decoder
is deferred; its intended workflow is documented there.
