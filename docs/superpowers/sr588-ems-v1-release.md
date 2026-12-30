# SR588 EMS V1.0 — Internal Release Evidence

**Hold for board verification.** Internal checks on 30 December 2026 against baseline `22d6a8b`. No binary was handed off.

## Fresh build results

All 10 host test groups passed. Isolated Keil rebuilds of SR588 returned zero errors and warnings for all three valid modes. Enabling both EMS modes failed with the expected diagnostic and no AXF. The working tree keeps `EMS_TEST_CODE_ENABLE 0`.

Both application and combined production and vendor binaries match their own baseline except for the eight-character build time. Disassembly differences are confined to two timestamp data words per mode. No guided symbols were allocated in either build. Callback data outside the timestamp remained byte-identical.

| Image | Code | RO | RW | ZI | RW+ZI | Delta vs. corresponding baseline (Code / RO / RW / ZI / RW+ZI) |
|---|---:|---:|---:|---:|---:|---|
| Guided `guided8` | 29,532 | 27,692 | 1,704 | 28,012 | 29,716 | Not applicable |
| Production `prod8` | 101,682 | 42,550 | 2,268 | 60,392 | 62,660 | 0 / 0 / 0 / 0 / 0 |
| Vendor `vendor8` | 101,470 | 42,550 | 2,268 | 60,392 | 62,660 | 0 / 0 / 0 / 0 / 0 |

Guided vs production delta is **−72,150 Code, −14,850 RO, −564 RW, −32,380 ZI, and −32,944 RW+ZI bytes**. The reported 65,536-byte RAM region leaves 35,820 bytes after guided RW+ZI, before stack allocation and runtime high-water. No stack high-water measurement is present; do not claim stack margin from linker totals alone. Production and vendor differ by 212 Code bytes, with other reported categories equal.

## Flash, checksum, and packaging

The original guided build failed the checksum. A stable guided configuration tag replaces the changing build time. The guided reference is now `0xF005`. Recalculate after every firmware or toolchain change. The existing startup comparison and failure path remain enabled.

- Guided application loads at `0x01010000`. Its first region ends at `0x01010140`. The next starts at `0x01010200` and ends at `0x0101E170` including compressed RW data. Both the gap and trailing padding up to the reference contain `0xFF`. All guided application load bytes fall inside the 16-bit XOR range `[0x01010000, 0x0102F496)`. The separate four-byte reference at `0x01036000` does not overlap. The map also lists a startup region at zero outside the packaged application. Verify actual vector setup and flash readback on hardware.
- Two independent clean builds produced identical application and combined hashes. Offline XOR matched the reference in both packages. Flipping a bit in memory produced a mismatch. Actual startup on a board remains unverified.
- Production XOR matched `0x5741`. Vendor XOR was `0xC6F5` against `0x5741`, identical to the vendor baseline. Production and vendor loads reach exclusive ends `0x010337BC` and `0x010336EC`, beyond validation. Both legacy ranges and references remain unchanged.
- Guided linked symbols exclude BT initialization/progress, BT and USB receive, legacy self-test, ESC/GS, barcode and QR handlers. BT, USB and UART interrupt labels share the default loop at `0x010100BA`. USB detection and BT indicator GPIO remain for power sensing and LED tests. Some unused feature buffers remain allocated. Static inspection cannot prove board isolation.
- The combined package starts at `0x01000200`. Its prefix includes Bluetooth/BLE and UART diagnostic text. Withhold it. Confirm the installed bootloader and programming format before considering application-only programming. Neither image is approved.

| Internal V1.0 artifact | Bytes | SHA-256 |
|---|---:|---|
| SR588.bin | 155652 | `7a1ba5e8b143cbec8025aef65d0b274fd4d179a77cb128e71d4b3f293c7b621b` |
| SR588_ALL.bin | 220676 | `e7a9434c0f7e1fd0c88bbb7d3b5347b0425239323c9117ceebaf79cede990f00` |

## Hardware and release checklist

Still required on the exact fresh candidate and identified test board:

1. Verify flash contents and boundaries, checksum success and deliberate mismatch failure, packaging format, and exact staged-file identity. Record release version, filename, byte length, and a new SHA-256 in the final internal record.
2. Measure stack high-water during report formatting with interrupts active. Reconcile it with fresh Code/RO/RW/ZI totals and baseline deltas.
3. Test production boot, BT/USB and configured serial printing, feed, K2 diagnostic print, charging indicators, paper recovery, battery warning, and shutdown. Compare legacy vendor LEDs, startup tones, TP commands, and K2 behavior with its original image; log pre-existing issues separately.
4. Test guided cold boot and repeated power cycles, PASS and FAIL verdicts, every single failure and timeout, fault recovery, external isolation, and startup key combinations. Check ordinary feed, dump and self-test shortcuts, charger detection, protective shutdown, and all six LEDs. Confirm only approved guided prompts and the internal receipt print.
5. Reject release if excluded behavior remains, safety behavior fails, checksum coverage is unresolved, or the manufacturing programming format is unconfirmed. Restore the working-tree switch to `EMS_TEST_CODE_ENABLE 0` after the fresh release build workflow.
