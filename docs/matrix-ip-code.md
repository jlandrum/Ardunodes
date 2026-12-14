# LED-matrix IP code

Status: firmware encoder implemented; decoder deferred at the user's request.
The encoder is not yet uploaded or visually verified on hardware.
Settings offers encoded IP (default) or scrolling text; the choice persists.

## Intended experience

When no app is loaded, display a static pattern encoding the IPv4 address
on the integrated 12-column by 8-row LED matrix. A future editor can decode
it from a camera/photo, or let the user manually toggle a matching pixel grid.
Keep scrolling text as an optional fallback. Show connection status when
there is no IP; never encode a stale address as current.

## Version 1 format

Use a fixed, asymmetric outer frame to identify orientation and locate the
matrix. The 10x6 interior provides 60 payload bits, in row-major order:

| Field | Bits |
| --- | ---: |
| Magic identifier, 0xAD | 8 |
| Format version, 1 | 4 |
| IPv4 address, network byte order | 32 |
| CRC-16/CCITT-FALSE | 16 |

CRC input: bytes [0xAD, 0x01, ip0, ip1, ip2, ip3]. Initial value
0xFFFF, polynomial 0x1021, no reflection, no final XOR. This is an Ardunodes
format, not a QR code. It detects read errors; it does not correct them.

## Future decoder scope

- Manual 12x8 clickable grid with checksum verification and copyable IP.
- Optional photo/camera input processed locally in the browser.
- First camera version can ask the user to mark the outer LED centers;
  sample the grid with perspective correction and an adjustable threshold.
- Recognize rotation/mirroring, verify frame, identifier, version, and CRC.
- Show no decoded address when validation fails. Never auto-navigate to an
  unverified address. Camera permission is optional; manual entry always works.
- Preserve a stable displayed pattern long enough for entry/capture.

Before implementing the decoder: add shared test
vectors for firmware and editor, test corrupted patterns, and validate real
camera captures under varied brightness and UNO matrix refresh timing.

The top frame row is all on. The bottom row alternates on/off, starting on
at the left. The left side is on; the right side is off (excluding corners,
which follow the top/bottom row rules). Interior bits are most-significant
bit first. Disconnecting Wi-Fi removes the code and shows NO WIFI.

Reference vector: 192.168.1.42 produces CRC 0x1AAA and the following rows
(1 = lit). A decoder implementation should use this as a compatibility test.

```text
111111111111
110101101000
101110000000
110101000000
100000100100
110100001100
110101010100
101010101010
```
