# SR588 EMS • Firmware flow and operator checks

**Guided EMS v1 is planned for 8 January 2027.** [Section 12](#12-proposed-guided-test) defines the six checks for this release. Sections 1–10 describe the existing firmware, including legacy test-point behavior.

**Start with the build switches.** The checked-in source has EMS **off**. The vendor build adds a timed LED and buzzer check and drives outputs for external measurements. The operator decides whether the board passes. Only the [proposed guided test](#12-proposed-guided-test) collects six results and prints a verdict.

[Full journey](#1-complete-execution-path) · [Checksum loop](#3-flash-validation) · [Startup signals](#4-power-key-and-startup-signals) · [Test points](#5-idle-loop-and-test-points) · [Paper](#6-paper-out-and-recovery) · [K2](#7-k2-events) · [Self-test](#8-self-test-and-printing) · [Shutdown](#9-background-events-and-shutdown) · [Comparison](#11-existing-vs-proposed)

**How to read this file** — Open Markdown Preview with Mermaid enabled. Follow the first diagram from top to bottom. Numbered boxes point to detailed diagrams below. Timings are nominal firmware values. GPIO levels describe commands issued by the code. Physical LED output, sound, voltages and paper quality require a board check.

## 1. Complete execution path

This is the existing SR588 RAM-buffer printer path. **Build** diamonds describe compile-time choices. All other diamonds describe runtime checks. The 1 ms timer runs alongside the foreground code until interrupts are masked or power is removed.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A([Power key pressed]) --> B["main • Set clock and callbacks<br/>Initialize system and GPIO"]
    B --> C{"Build • Validation enabled?"}
    C -->|Yes| D["3 • Calculate flash checksum<br/>Store comparison result"]
    C -->|No| E["Enable interrupts and finish peripheral setup<br/>BT, timers, motor, print head, RFID, SPI, USB, ADC"]
    D --> E
    E --> F{"Validation enabled<br/>and checksum wrong?"}
    F -->|Yes| G["3 • Mask interrupts<br/>Refresh watchdog"]
    G --> H["Power and status LEDs<br/>250 ms ON, 250 ms OFF"] --> G
    F -->|No| I{"4 • Handler_main<br/>Power key still down?"}
    I -->|No| J["Request power off"]
    J -->|Power lost| K([Stopped])
    J -->|Still executing| L["Read drive voltage"]
    I -->|Yes| L
    L --> M{"Build • EMS enabled?"}
    M -->|Yes| N["Six LEDs and buzzer ON for 2 s<br/>Buzzer and five LEDs OFF, wait 50 ms"]
    M -->|No| O["Two short beeps<br/>Power LED ON, status OFF"]
    N --> O
    O --> P{"Power key released?"}
    P -->|No| Q["Read voltage and feed watchdog"] --> P
    P -->|Yes| R["Enable running power logic<br/>Initialize printer, buffers and sensors"]
    R --> S{"K2 down at both samples<br/>100 ms apart?"}
    S -->|Yes| T["Select USB dump receiver<br/>8 • Queue standard self-test"]
    S -->|No| U{"Print data waiting?"}
    T --> U
    U -->|Yes| V["8 • Check paper, parse and print<br/>Service motor and thermal head"] --> U
    U -->|No| W["5 • Idle service<br/>Sample voltage and paper sensors"]
    W --> X{"Paper present?"}
    X -->|No| Y["6 • Paper alarm and recovery loop"]
    Y -->|Restored| Z{"Self-test flag set?"}
    X -->|Yes| Z
    Z -->|Yes| AA["Check for dump mode"]
    Z -->|No| AB{"7 • Validation enabled<br/>and K2 double tap pending?"}
    AB -->|Yes| AC["8 • Queue standard self-test"]
    AB -->|No| AD["5 • EMS outputs and/or normal feed<br/>according to build switches"]
    AA --> AE["Apply stopped-printer cleanup if needed"]
    AC --> AE
    AD --> AE --> U
    E -.-> BG["9 • Timer 0 while interrupts enabled<br/>Charge, low battery, power key and K2"]
    BG -.->|Shutdown condition| SH([Power off or reset])
    classDef fault fill:#fff0ea,stroke:#bd4518,color:#702407
    classDef vendor fill:#ddf6ee,stroke:#148469,color:#084c40
    class G,H,SH fault
    class N,AD vendor
```

**Where the journey ends** — A mismatch loops indefinitely. A successful boot returns to printer service after each job. There is no automatic EMS welcome receipt, end-of-test state or stored board verdict.

## 2. Build switches and initialization

| Setting | Checked-in source | Vendor configuration described in the source | Effect |
|---|---:|---:|---|
| `EMS_VENDOR_CODE` | 0 | 1 | Defines `EMS_VENDOR_TEST_CODE` for the startup check, test-point outputs and receive/LED changes. |
| `ACTUAL_Implementation` | 1 | 0 | Defines `Actual_Code` for ordinary K2 paper feed. |
| `VALIDATION_CODE` | 1 | 1 here | Independently defines `VALIDATION_TEST_CODE_CR1` for the checksum, K2 events and extra self-test fields. |
| `DELAY_IN_MS` | 2000 | 2000 | Sets the long startup stimulus. |
| `ON_TIME` / `OFF_TIME` | 100 / 100 | 100 / 100 | No active references found. The two short beeps use literal 100 ms delays. |

The first two switches are independent. With both set to 1, the EMS outputs and ordinary K2 feed can both run. With both set to 0, neither idle branch runs. The vendor comments specify the first two settings only. Validation is shown enabled to match the reviewed source.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["main • Set HCLK, clear counters and power flag"] --> B["Register Timer 0, motor, line and service handlers<br/>Register serial and USB receive paths"]
    B --> C{"Build • EMS enabled?"}
    C -->|Yes| D["Keep default BT receive callback<br/>It returns zero"]
    C -->|No| E["Install BT_ReceiveNBytes<br/>for normal Bluetooth printing"]
    D --> F["Initialize system and GPIO"]
    E --> F
    F --> G["3 • Compare checksum if enabled"]
    G --> H["Unmask interrupts, initialize Bluetooth and GPIO 32"]
    H --> I["Initialize print timers and service<br/>Start 1 ms system tick"]
    I --> J["Initialize motor, thermal head, RFID,<br/>SPI flash, USB and ADC"]
    J --> K["3 • Act on validation result"]
```

**Bluetooth still starts.** EMS skips the normal Bluetooth print receiver assignment. Connection monitoring and USB remain active. Dump mode can replace receive callbacks later. Three older names in `ReceiveBufferPro.h` refer to TP1/TP2, Bluetooth and LEDs, but no active tests of those names were found.

**Evidence** — [Switches](Code/macros.h#L7) · [Keil target](MDK/SR588.uvprojx#L341) · [Initialization](Source/main.c#L32) · [Default BT receiver](PDL/PDL.c#L2122) · [Legacy names](Code/ReceiveBufferPro.h#L8). The [saved linker map](MDK/Listings/SR588.map#L3086) removes `LED_PowerON_Status` as unused. The image on a specific board still needs independent verification.

## 3. Flash validation

**A mismatch blocks the printer before the EMS startup check.** Calculation happens early in `main()`. The branch to the failure loop happens after peripheral setup.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A{"Build • VALIDATION_CODE = 1?"}
    A -->|No| B["Finish peripheral initialization"] --> OK([Enter Handler_main])
    A -->|Yes| C["Read golden_checksum = 0x5741<br/>Start at 0x01010000 with sum = 0"]
    C --> D{"Address below 0x0102F496?"}
    D -->|Yes| E["XOR the next 16-bit word into sum"]
    E --> F{"At an 8 KiB boundary?"}
    F -->|Yes| G["Refresh watchdog"] --> H["Advance address by 2 bytes"]
    F -->|No| H
    H --> D
    D -->|No| I{"Calculated value matches?"}
    I -->|Yes| J["Set g_Checksum_Flag to 1"]
    I -->|No| K["Flag stays at initial zero"]
    J --> L["Finish peripheral initialization<br/>Clear g_totaldatanum"]
    K --> L
    L --> M{"g_Checksum_Flag = 1?"}
    M -->|Yes| OK
    M -->|No| N["Clear g_PowerFlag<br/>Call Flash_Checksum_Failed"]
    N --> O["Mask interrupts once"]
    O --> P["Enter while 1<br/>Refresh watchdog"]
    P --> Q["Repeat 25 times<br/>Delay 10 ms, feed watchdog<br/>Set power and status LEDs ON"]
    Q --> R["Repeat 25 times<br/>Delay 10 ms, feed watchdog<br/>Set both LEDs OFF"]
    R -->|Forever| P
    classDef fault fill:#fff0ea,stroke:#bd4518,color:#702407
    class N,O,P,Q,R fault
```

| Observation | Meaning |
|---|---|
| Power and status LEDs blink together at about 2 Hz | The failure loop commands about 250 ms ON and 250 ms OFF. It services the watchdog and never reaches the interrupt re-enable line. |
| No button response, welcome print or retry in this loop | A reset or power cycle restarts validation. The same image will fail again if the discrepancy persists. |
| Match or validation disabled | Startup continues. Neither outcome establishes that the LEDs, keys or print mechanism work. |

The active address range spans **128,150 bytes** or **64,075 words**, with the upper bound excluded. An older comment says 64 KiB. The chart follows the active constants. Rebuilding with different switches can change the expected checksum. Verify the reference against the intended image.

**Evidence** — [Comparison and dispatch](Source/main.c#L60) · [Flash bounds](Code/flash.h#L11) · [Reference](Code/flash.c#L1516) · [Calculation and failure loop](Code/flash.c#L2243).

## 4. Power key and startup signals

**The expected vendor sound is one long beep followed by two short beeps.** The two short beeps also run in regular firmware. The timing below starts when the EMS outputs are commanded ON.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["Handler_main reads PA6"] --> B{"PA6 LOW, key pressed?"}
    B -->|No| C["Call Power_off"]
    C --> D{"Charger wake bit set?"}
    D -->|Yes| E["Skip power-control write"]
    D -->|No| F["Clear power-control bit"]
    F -->|Power removed| G([Stopped])
    F -->|CPU continues| H["Clear running flag and read voltage"]
    E --> H
    B -->|Yes| H
    H --> I{"Build • EMS enabled?"}
    I -->|Yes| J["LED_PowerON_Status<br/>All six LEDs and buzzer ON for 2000 ms"]
    J --> K["Buzzer, charge LEDs, BT and status OFF<br/>Leave power LED ON, wait 50 ms"]
    K --> L["Beep 100 ms, quiet 100 ms<br/>Repeat once"]
    I -->|No| L
    L --> M["Status OFF, power LED ON"]
    M --> N{"PA6 still LOW?"}
    N -->|Yes| O["Read voltage and refresh watchdog"] --> N
    N -->|No| P["Set g_PowerFlag to 0xA5E3<br/>Enable running key and BT indication logic"]
    P --> Q["Initialize printer parameters and RAM buffers<br/>Sample temperature, voltage and paper<br/>Clear g_SelfRunFlag"]
    Q --> R["Take 32 paper-gap samples<br/>Calculate strobe timing"]
    R --> S["8 • Check K2 twice if initially pressed"]
```

| Time from EMS start | Buzzer on PC10 | LED commands |
|---|---|---|
| 0–2000 ms | Continuous tone | All six ON |
| 2000–2050 ms | Quiet | Five OFF, power stays ON |
| 2050–2150 ms | First short tone | Power stays ON |
| 2150–2250 ms | Quiet | Power stays ON |
| 2250–2350 ms | Second short tone | Power stays ON |
| 2350–2450 ms | Quiet | Status OFF and power ON reaffirmed at the end |

The 2.45 s sequence excludes initialization and time spent waiting for key release. `Delay1ms()` waits on the timer and services the watchdog. The power LED OFF call inside `LED_PowerON_Status()` is commented out. No operator confirmation is collected.

| Board signal | GPIO | Firmware use |
|---|---|---|
| Power key, called K1 here | PA6 | Active LOW. K1 is inferred from the two-key layout. |
| Feed key, K2 | PC9 | Active LOW. Also selects self-test. |
| Power and status LEDs | PB2, PC7 | Both blink together on checksum failure. |
| Battery LEDs 1, 2, 3 | PC1, PC2, PC3 | USB charging logic may change them during the check. |
| Bluetooth LED and buzzer | PC6, PC10 | Link indication and sound output. |

**Evidence** — [Power entry](Code/PrintCore.C#L2000) · [Power-off implementation](Librarier/sdk/yc_power.c#L31) · [EMS outputs](Code/LED_Status.c#L171) · [Delays](Code/PrintCore.C#L1438) · [GPIO definitions](BSP/RD_V2_DeviceBSP.h#L162).

## 5. Idle loop and test points

**The vendor build drives two outputs for an external measurement.** The firmware never compares TP1 or TP2 with an acceptance limit. The order of the GPIO writes matters.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A{"PrinterCore_RAM<br/>Receive buffer empty?"} -->|No| B["Read next byte and parse command"]
    A -->|Yes| C["Enter idle service, status LED OFF<br/>Service USB if needed"]
    C --> D{"Printing stopped?"}
    D -->|Yes| E["Drive power DIS writes PC12 LOW<br/>Refresh voltage level after 10 s idle"]
    D -->|No| F["Sample drive voltage, paper-out and gap<br/>Service USB status and PrinterLPS"]
    E --> F
    F --> G["6 • Wait for paper if required<br/>Refresh watchdog"]
    G --> H{"g_SelfRunFlag = 0xAA?"}
    H -->|Yes| I["8 • Check K2 pulse count for dump mode"]
    H -->|No| J{"Validation active and<br/>K2 double tap pending?"}
    J -->|Yes| K["Clear event and queue self-test"]
    J -->|No| L{"Build • EMS enabled?"}
    L -->|Yes| M["Feed watchdog<br/>PA11 HIGH, PC12 HIGH"]
    L -->|No| N{"Actual_Code compiled<br/>and K2 held LOW?"}
    M --> N
    N -->|Yes| O["Enable both outputs<br/>Run 50 motor steps repeatedly until release<br/>Disable PC12 and PA11"]
    N -->|No| P{"Printing stopped?"}
    I --> P
    K --> P
    O --> P
    P -->|Yes| Q["Clear all strobes<br/>Disable PA11 only outside EMS"]
    P -->|No| R{"Data now waiting?"}
    Q --> R
    R -->|No| D
    R -->|Yes| S["Update motor and head timing<br/>If temperature level below 4, wait 2 s"]
    S --> T["Enable PA11, assert PC12 repeatedly<br/>Wait 500 ms"] --> B
    B -->|Next request| A
    classDef vendor fill:#ddf6ee,stroke:#148469,color:#084c40
    class M vendor
```

### What the output commands mean

| Call | Pin | Nearby source comment | GPIO macro actually selected |
|---|---|---|---|
| `_POWER_EN()` | PA11 | LOW | `SET_H_O_POWER_EN` → HIGH |
| `_POWER_DIS()` | PA11 | HIGH | `SET_L_O_POWER_EN` → LOW |
| `_Drive_Power_EN()` | PC12 | HIGH | `SET_H_O_SWITCH` → HIGH |
| `_Drive_Power_DIS()` | PC12 | Some comments say HIGH | `SET_L_O_SWITCH` → LOW |

```mermaid
sequenceDiagram
    participant Firmware as Idle loop
    participant Drive as PC12
    participant Power as PA11
    loop Stopped, paper present, no self-test or new data
        Firmware->>Drive: LOW at idle entry
        Note over Firmware,Drive: Read sensors and process paper status
        Firmware->>Power: HIGH in the EMS branch
        Firmware->>Drive: HIGH in the EMS branch
        Note over Firmware,Power: Clear strobes and skip PA11 disable
    end
```

**Measurement caveat** — PC12 can alternate LOW and HIGH in successive passes. Paper-out handling can extend its LOW interval. Once the self-test flag is set, the normal EMS re-enable branch is skipped. The code alone cannot establish the waveform, external circuit polarity, TP1/TP2 mapping or expected voltages. Confirm those against the schematic and a physical board before using a reading as a pass criterion.

**Evidence** — [Idle entry](Code/ReceiveBufferPro.c#L740) · [Vendor and feed branches](Code/ReceiveBufferPro.c#L911) · [Print wake-up](Code/ReceiveBufferPro.c#L1030) · [PA11 driver](PDL/PDL.c#L1091) · [PC12 driver](PDL/PDL.c#L1223) · [Pin macros](BSP/RD_V2_DeviceBSP.h#L277).

## 6. Paper out and recovery

**Three spaced warning beeps can mean paper is missing.** They are separate from the startup tones and the proposed operator-triggered buzzer test.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["PrinterLPS reads paper sensor"] --> B{"Below paper threshold?"}
    B -->|No| C([Return to printer service])
    B -->|Yes| D["Delay briefly and resample twice<br/>Return early if paper is detected"]
    D -->|Recovered| C
    D -->|Still low| E["Reset elapsed time and hold counter"]
    E --> F{"Paper still missing?"}
    F -->|Yes| G{"At 1, 2 or 3 seconds?"}
    G -->|Yes| H["Buzzer ON 100 ms and OFF 100 ms"]
    G -->|No| I["Resample paper and feed watchdog"]
    H --> I
    I --> J{"K2 held?"}
    J -->|Yes| K["Wait 10 ms and increment hold count"]
    K --> L{"Count above 500?"}
    L -->|No| J
    L -->|Yes| M["Status LED steady ON<br/>Reload printer defaults in RAM<br/>Delay 2 s, clear count and resume blinking"] --> J
    J -->|No| N["Clear hold count and enable status blink<br/>Handle pending status byte if available"] --> F
    F -->|No| O["Stop blinking, turn status OFF<br/>Verify paper with two more samples"]
    O -->|Either low| P["Clear hold counter"] --> F
    O -->|Both accepted| Q["Set recovery flags and process<br/>remaining status bytes"] --> C
```

The wait can continue indefinitely. The alarm tests exact timer values, so blocking work may skip a beep. A long K2 hold here can reload defaults after about five seconds. The current CR3 path leaves the flash save/read calls commented out. During this wait the foreground cannot advance to the ordinary idle K2 or test-point branch.

**Evidence** — [Paper detection and recovery](Code/PrintCore.C#L5135) · [Status blinking](Code/PrintCore.C#L1175) · [CR3 switch](Code/macros.h#L21).

## 7. K2 events

Timer 0 calls `SysTickProFun()` and then, with validation enabled, `K2_Driver_Update()`. The driver samples PC9 about once per millisecond. It reports events through one shared flag.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A([K2_IDLE]) --> B{"PC9 LOW?"}
    B -->|No| A
    B -->|Yes| C["K2_DEBOUNCE_PRESS<br/>Wait 20 ticks"]
    C --> D{"Still LOW?"}
    D -->|No| A
    D -->|Yes| E["K2_WAIT_RELEASE<br/>Start hold timer"]
    E --> F{"Released?"}
    F -->|No| G{"Held for 500 ticks?"}
    G -->|No| F
    G -->|Yes| H["Emit HOLDING = 3<br/>K2_HOLD"]
    H --> I{"Released?"}
    I -->|No| I
    I -->|Yes| J["Clear event to NONE = 0"] --> A
    F -->|Yes| K["K2_DEBOUNCE_RELEASE<br/>Wait 20 ticks"]
    K --> L["K2_WAIT_SECOND_TAP<br/>Start 300 ms window"]
    L --> M{"New LOW detected?"}
    M -->|Yes| N["Emit DOUBLE_TAP = 2<br/>Start second press debounce"] --> C
    M -->|No| O{"300 ticks elapsed?"}
    O -->|No| M
    O -->|Yes| P["Emit SINGLE_TAP = 1"] --> A
```

**Three details affect a guided test**

1. The second LOW publishes the double tap **before** the second press finishes debouncing. The release debounce waits 20 ticks without rechecking the pin.
2. The idle code consumes the double tap for self-test. Ordinary feed reads the physical key directly. A held key can move the motor in a regular build before gesture processing finishes.
3. A single flag can be overwritten if foreground processing is delayed. K1 has separate shutdown logic and no equivalent double-tap handler.

**Evidence** — [1 ms interrupt](BSP/RD_V2_DeviceBSP.c#L602) · [Dispatch order](PDL/PDL.c#L346) · [K2 driver](BSP/RD_V2_DeviceBSP.c#L1032) · [Idle event handling](Code/ReceiveBufferPro.c#L939).

## 8. Self-test and printing

**Three routes call `SetSelftestData()`.** Two involve the feed button. The third comes from the printer command parser.

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["Startup after paper-gap sampling"] --> B{"K2 LOW?"}
    B -->|No| C["Enter ordinary printer loop"]
    B -->|Yes| D["Delay 100 ms"] --> E{"K2 still LOW?"}
    E -->|No| C
    E -->|Yes| F["Select USB dump receive callback"]
    C --> G{"Idle, validation active,<br/>flag clear and K2 double tap?"}
    G -->|No| H["Continue printer service"]
    G -->|Yes| I["Consume K2 event"]
    J["Parser receives DC2 54<br/>Bytes 0x12 and 0x54"] --> K["SetSelftestData"]
    F --> K
    I --> K
    K --> L["Mask interrupts, reset printer parameters<br/>Clear receive and command counters<br/>Unmask interrupts"]
    L --> M["Set g_SelfRunFlag to 0xAA<br/>Enable PA11, set line spacing to 6"]
    M --> N["Queue printer, battery, temperature,<br/>Bluetooth and font information"]
    N --> O["Append QR, address barcode, character sample,<br/>completion text and ESC @ reset command"]
    O --> P["Publish buffer length and feed watchdog"]
    P --> Q["Normal parser, motor and print timers<br/>produce the receipt"]
    Q --> R["Back to idle with flag still 0xAA"]
    R --> S{"More than 9 counted feed events<br/>and key released with timer above 500 ms?"}
    S -->|Yes| T["Select USB and BT dump handlers<br/>Queue dump-mode data"] --> H
    S -->|No| H
```

**After printing** — Startup clears `g_SelfRunFlag`. The self-test sets it to `0xAA` before printing. No corresponding clear after print completion was found in the active sources. While set, it takes priority over the ordinary K2 double-tap, manual feed and EMS test-point branches. For dump mode the firmware counts fresh K2 edges, restarting its timer on each edge. A release with the timer above 500 ms clears the count after checking it. The command parser has its own route. The flag cannot prove the paper actually printed.

### How the queued receipt reaches paper

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["Foreground selects line buffer A or B<br/>Read paper sensor and call PrinterLPS"] --> B{"Paper available?"}
    B -->|No| C["Section 6 • Wait for paper<br/>Recovery consumes queued status bytes"]
    C -->|Paper restored| D["Resume parser with remaining data"]
    B -->|Yes| D
    D --> E["Parse text, line breaks, QR and barcode commands<br/>Prepare line data for printing"]
    E --> F["Timer 1 • ProcessMotoLineData<br/>Refresh watchdog and drive power"]
    F --> G{"Previous strobe active or<br/>line transfer still busy at boundary?"}
    G -->|Yes| H["Reschedule Timer 1 and return"] --> F
    G -->|No| I{"Print end reached at line boundary?"}
    I -->|No| J["Coordinate motor steps and line timing<br/>Timer 2 sends line data via OneLinePrintDataSend"]
    J --> K["Use head strobes for populated dots<br/>Advance to next print cycle"] --> F
    I -->|Yes| L["Clear strobes and disable motor<br/>Set stopped flag and disable Timer 1"]
    L --> M([Return to idle service])
```

The diagram groups work shared by the foreground and two interrupt handlers. Paper recovery passes queued bytes through `NpReturnStatus()` and resets the input position. **Check the whole receipt after a paper interruption.** The firmware does not guarantee an automatic reprint of the missing section.

**Evidence** — [Line preparation](Code/PrintCore.C#L2464) · [Motor and strobe timing](Code/PrintCore.C#L3034) · [Print completion](Code/PrintCore.C#L3294) · [Line data](Code/PrintCore.C#L3903) · [Paper recovery](Code/PrintCore.C#L5300).

### What the operator sees

This condensed example uses placeholders for measurements and device-specific values. The validation build adds the POSIFLOW title and checksum. The source also prints a Bluetooth password field, redacted here.

```text
   <<< POSIFLOW TEST PRINT >>>
[PrinterInfo]
System: <BT name>[ESC]
Version: V1.34
Modify: <build time and date>
Checksum: <calculated value>
Vol: <voltage>  <battery level>
Temp: <temperature>
Milemeter:0.246m
Encode:ASCII   Codepage:CP437
MBCS:ENABLE    CmdEnlarge: ENABLE
FontSize:Normal

[BlueToothInfo]
BT Name: <device name>
BT PWD: <redacted>
BT Mode: BR/EDR+BLE
MAC: <device address>
BT Ver: Ver1.2.5

[FontInfo]
ASCII: 12x24,9x17
DODEPAGE: 12x24,9x17
[QRTest]    <QR code>
[BT ADDR]   <address barcode>
<character sample 0x20 through 0xFF>
Posiflow Selftest Finished!
```

The voltage, temperature and device address come from runtime values. The version strings and `Milemeter:0.246m` are literals. A completion line means the firmware queued that text. The operator must inspect print quality and readability separately.

**Evidence** — [Startup K2 path](Code/PrintCore.C#L2434) · [Command path](Code/ParseESC.c#L702) · [Receipt assembly](Code/PrintCore.C#L4668) · [Flag initialization](Code/PrintCore.C#L2356) · [Post-test branch](Code/ReceiveBufferPro.c#L911).

## 9. Background events and shutdown

Timer 0 shares the LEDs and buzzer with the foreground. A charging indication, paper alarm or shutdown tone can change what the operator observes.

### Battery, charging and Bluetooth

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["Timer 0 tick • Increment counters"] --> B{"Paper blink flag active<br/>and LED timer above 500 ms?"}
    B -->|Yes| C["Toggle status LED and clear LED timer"] --> D{"USB detected?"}
    B -->|No| D
    D -->|Yes| E["Reset idle counter"] --> F{"Charge status input HIGH?"}
    F -->|Yes| G["Reset battery display timer<br/>Update charge LEDs from voltage"]
    F -->|No| H["Advance charge LED animation<br/>when timer exceeds 500 ms"]
    D -->|No| I["Reset animation pattern<br/>Update voltage LEDs only outside EMS"]
    I --> J{"Drive voltage at or below 3440 mV?"}
    J -->|No| K["Clear low-voltage counter"]
    J -->|Yes| L["Increment low-voltage counter"]
    L --> M{"Counter above 10000?"}
    M -->|Yes| N{"Counter below 11000?"}
    N -->|Yes| O["Buzzer ON<br/>Return from SysTickProFun"]
    N -->|No| P["Buzzer and all LEDs OFF<br/>Request power off, reset if still running"]
    M -->|No| Q{"g_PowerFlag = 0xA5E3?"}
    G --> Q
    H --> Q
    K --> Q
    Q -->|No| R["Skip running BT and power-key logic"]
    Q -->|Yes| S["BT LED follows connection code 0xA1<br/>Check power key below"]
    classDef fault fill:#fff0ea,stroke:#bd4518,color:#702407
    class O,P fault
```

Without USB, about 10 seconds of accumulated low readings trigger a warning. At 11,000 counts the firmware requests shutdown. A higher unplugged reading clears the counter. The USB branch bypasses this check. The separate ten-minute inactivity shutdown block is commented out.

### Power key after startup

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A{"PA6 LOW?"} -->|No| B["If held over 400 ticks, silence buzzer<br/>Reset power timer"] --> C([Continue tick])
    A -->|Yes| D["Status LED OFF<br/>Reset battery display timer"]
    D --> E{"Power timer above 400?"}
    E -->|No| F["Buzzer OFF, clear g_BeepCount"] --> G([Return from SysTickProFun])
    E -->|Yes| H{"g_BeepCount below 1000?"}
    H -->|Yes| I["Buzzer ON"] --> G
    H -->|No| J["Buzzer and all LEDs OFF"]
    J --> K{"PA6 released?"}
    K -->|No| L["Refresh watchdog inside wait loop"] --> K
    K -->|Yes| M["Call Power_off"]
    M -->|Still executing| N([soft_reset])
    M -->|Supply removed| O([Powered down])
```

For a fresh press after idle, `g_BeepCount` is cleared throughout the first 400 ticks. Expect the warning near **0.4 s** and the shutdown wait near **1.4 s** if held continuously. Releasing earlier avoids that shutdown path. Once the wait begins, the handler stays inside it until release. K1 confirmations must account for this behavior.

**Evidence** — [Tick handler](Code/PrintCore.C#L1135) · [Battery threshold](Code/LED_Status.h#L13) · [Power key](Code/PrintCore.C#L1263) · [Charge display](Code/LED_Status.c#L28).

## 10. Operator checklist for the existing vendor build

1. **Start with paper loaded.** Hold the power key through the initial check and release it after startup. Simultaneous continuous power/status blinking is the checksum-failure signature.
2. **Observe all six LEDs and listen.** Expect about 2 seconds of sound with all six LEDs commanded ON, followed by two short tones. Five LEDs switch OFF while the power LED stays ON. USB charging can change that display.
3. **Check TP1 and TP2 before invoking self-test.** Use the board’s approved test-point mapping and limits. PC12 may pulse. The firmware records no electrical result.
4. **Double-tap K2 with validation enabled.** Alternatively, holding K2 through the startup samples queues the self-test earlier and bypasses the usual idle measurement opportunity.
5. **Inspect the receipt manually.** Check text, paper advance, QR code and barcode. Record failures externally. The firmware provides no combined verdict.

## 11. Existing vs proposed

The middle column describes **EMS enabled, normal feed disabled, validation enabled**. The last column describes the requested workflow and proposed defaults.

| Capability | Existing vendor build | Proposed guided build |
|---|---|---|
| Compile-time selection | Independent EMS, feed and validation switches | Coordinate test behavior with one EMS selection |
| Power-on detection | Reads PA6 and waits for release | Require a fresh K1 press after startup |
| Flash checksum | Separate validation gate | Retain when enabled. A mismatch blocks testing. |
| Startup action | Timed LED and buzzer check | Print welcome, actual chip ID and first instruction |
| Printed instructions | None | Print one prompt at a time |
| K1 button check | Power control only | Detect, acknowledge and record K1 |
| K2 button check | Feed input and self-test trigger | Detect, acknowledge and record K2 |
| All LEDs ON | Automatic for 2 s | K1 commands all six ON |
| All LEDs OFF | Power LED stays ON | K2 commands all six OFF |
| LED confirmation | Visual inspection only | Separate YES/NO results for ON and OFF |
| Three short beeps | No dedicated test. Paper-out warning is separate. | K1 requests three short beeps |
| Long beep | Automatic 2 s startup tone | K2 requests one long beep |
| Buzzer confirmation | Listening only | Separate YES/NO results for both patterns |
| TP1 and TP2 | External measurement, PC12 may toggle | Excluded from v1. A future compile-time switch will control the entire measurement stage. |
| Bluetooth and USB | Communication services remain active | Disable external printing in guided mode. Defer both interface tests to later releases. |
| Printer self-test | Existing diagnostic receipt | Print the six-check EMS report with model and chip ID |
| K1 double tap | No detector | No report action |
| K2 double tap | Triggers self-test with validation | Trigger the EMS report only at the final prompt |
| Individual results | None | Six results for the current session |
| Failure identification | Operator records observations separately | Identify each failed check on paper |
| Overall verdict | No combined result | PASSED only for 6/6. Any recorded NO gives FAILED. |
| Print quality | Operator inspects output | Still manual unless a separate check is added |

## 12. Proposed guided test

### Version 1 release scope

**Target date — 8 January 2027.** The operator gets one prompt at a time. The report covers K1, K2, LEDs ON, LEDs OFF, three short beeps and one long beep. A NO remains recorded even if later checks pass. A fresh K2 double press at the final prompt prints the report. Only six passes produce PASSED.

| Feature | Guided EMS v1 | Later releases |
|---|---|---|
| TP1/TP2 | No measurement prompts, dedicated output control, waiting, report entries or effect on the six-check total | Add a dedicated stage with printed instructions and stable output control after confirming the electrical requirements. |
| Bluetooth | No Bluetooth printing or connectivity test. Include the Bluetooth indicator in the six-LED test. | Develop the Bluetooth functional test separately. |
| USB | No USB printing or communication test. Preserve power detection and charging protection. | Develop the USB functional test separately. |

**Proposed build controls.** Use `EMS_TEST_CODE_ENABLE` independently of the legacy `EMS_VENDOR_CODE`. When the new switch is off, preserve the existing build behavior. Keep the guided sequence in `ems_test_code/ems_test_code.c` and `ems_test_code/ems_test_code.h`.

Reserve `EMS_TP_TEST_ENABLE` for the future TP1/TP2 stage. Default it to 0. The stage will require both switches enabled. The same condition must control the printed instructions, state transitions, measurement outputs and any result handling. Regular printer power control must still work with the stage disabled. Confirm pin mapping, polarity, voltage limits, settling time and output release behavior before enabling it. Section 5 explains why the existing idle loop cannot guarantee stable outputs.

### K1 and K2 release handling and response timing

Ignore the initial power-on press until release. During guided operation, replace the production K1 warning and shutdown timing with the following rules. Leave the production path unchanged.

1. Require a fresh debounced press and release for both K1 and K2. A key held down cannot pass a button check, trigger a test action, answer a question or count as a completed tap.
2. Accept one input on debounced release if the key is valid for the current prompt. During confirmations K1 means YES and K2 means NO. Ignore overlapping keys until both are released.
3. At 3,000 ms of continuous hold, abort and request power off. Abort wins at the exact boundary. Suppress the release event, silence the buzzer, stop printing safely and discard the session. Never convert a hold into YES or a timeout verdict.
4. Only the initial button checks have a response deadline. Allow 3 seconds for K1 and a fresh 3 seconds for K2, each starting when its prompt is readable. Wrong keys cannot restart the deadline. If K1 is down at the deadline, resolve the abort hold before reporting a timeout. A held K2 cannot block the initial timeout.

**After the button checks** — Wait indefinitely for each LED and buzzer action, each YES/NO answer and the final K2 double press. Only the interval between the two K2 taps is timed. If that interval expires, discard the first tap and keep waiting without failing the session. Print the report only after the second fresh K2 release. The 3-second K1 abort remains available throughout, including while waiting for paper after startup release.

### Version 1 input and sound timings

| Event | Timing | Behavior |
|---|---|---|
| Final K2 double press | 300 ms | Measure from the first debounced release to the second debounced press, inclusive. Print once on the second release. A later press starts a new pair. |
| Three short beeps | 500 ms total | ON 100 ms, OFF 100 ms, ON 100 ms, OFF 100 ms, ON 100 ms, then OFF. |
| Long beep | 1,000 ms | ON continuously for 1 second, then OFF. |

The release-to-press convention follows the existing K2 driver. Accept a fresh answer only after the pattern ends and the question is printed. Ignore taps during playback. Continue monitoring the K1 abort and protection events.

### Interrupted sessions and failures

| Event | Guided EMS behavior |
|---|---|
| K1 or K2 fails to respond within 3 seconds | Print the step and expected key, e.g. `BUTTON TEST - K2 TIMEOUT`, print FAILED and terminate. Do not retry or mark untested checks as passed. |
| Operator selects NO | Record FAIL once and advance immediately after release. Never ask for a second confirmation. |
| No paper at startup | Wait for paper before starting the session or any response timer. |
| Paper runs out during a test or the report | Discard the entire session. After paper returns, start again at the welcome receipt. Never resume the interrupted step or report. |
| Low battery or overheated print head | Discard the entire session. Preserve protection and shutdown behavior. Start from the welcome receipt only after safe recovery or a subsequent valid boot. |
| Power lost | Discard all progress. On the next boot, run startup checks and begin a fresh session. |
| Checksum mismatch | Keep the existing power and status LED failure loop in section 3. Do not enter guided testing. |

Discarding a session clears all six results, counters, pending keys, timers, pending print data and verdict. Stop active stimuli and cancel the old print job safely. Wait for both keys to be released before accepting fresh input. Paper already printed cannot be erased. Only accept a complete report ending in EMS TEST COMPLETE.

### Result indication and manual shutdown

Print the same six-byte chip ID on the welcome receipt and report for traceability only. Skip ID validation. Only the six functional checks determine the verdict.

After the printer finishes the report or timeout message, keep the printer powered on and show the result on the status LED. Keep battery and thermal protection active.

| Outcome | Status LED |
|---|---|
| PASSED (6/6) | Steady ON |
| FAILED or button timeout | Blinking |

Ignore short presses and K2 double presses in this state. Hold K1 for 3 seconds to power off. The next power-on starts a fresh session.

### Version 1 sequence

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A([Startup allowed by section 3]) --> B["Wait for release and paper<br/>Clear results and print header, version and chip ID"]
    B --> C["Print Press K1<br/>Wait for a fresh press and release"]
    C -->|Fresh K1 press and release| D["Print K1 detected and record PASS<br/>Print Press K2"]
    D -->|Fresh K2 press and release| E["Print K2 detected and record PASS"]
    C -.->|3 s timeout| F["Print failed step and key<br/>Print FAILED and terminate"]
    D -.->|3 s timeout| F
    E --> G["1 • K1 turns six LEDs ON<br/>Confirm and record"]
    G --> H["2 • K2 turns six LEDs OFF<br/>Confirm and record"]
    H --> I["3 • K1 plays three short beeps<br/>Confirm and record"]
    I --> J["4 • K2 plays one long beep<br/>Confirm and record"]
    J --> K["Print Double press K2 to print the self-test report<br/>Wait for release and clear prior taps"]
    K --> L{"Second K2 press within 300 ms of release<br/>and second release detected?"}
    L -->|No| W["Keep waiting without reprinting"] --> L
    L -->|Yes| M["Queue EMS report with SR588, same chip ID,<br/>six results and pass and fail counts"]
    M --> N{"All six checks passed?"}
    N -->|Yes| O["Print PASSED 6/6"]
    N -->|Any FAIL| P["Print FAILED with failed check names"]
    N -->|Missing result| Q["Withhold PASSED<br/>Identify the missing check"]
    O -->|Printing complete| R["Status LED steady ON"]
    P -->|Printing complete| S["Status LED blinking"]
    F -->|Printing complete| S
    Q -->|Printing complete| S
    R --> T["Remain powered on until K1 held for 3 s"]
    S --> T
    T --> U([Power off])
    classDef good fill:#ddf6ee,stroke:#148469,color:#084c40
    classDef bad fill:#fff0ea,stroke:#bd4518,color:#702407
    class O good
    class P,Q bad
```

### Confirmation loop for each LED and sound check

```mermaid
%%{init: {"flowchart":{"nodeSpacing":22,"rankSpacing":30,"padding":8,"wrappingWidth":235}}}%%
flowchart TD
    A["Print action prompt once"] --> B{"Expected short press released?"}
    B -->|No or wrong key| B
    B -->|Yes| C["Apply LED state or play full sound pattern"]
    C --> D["Print observation question<br/>K1 = YES, K2 = NO"]
    D --> E{"Fresh response released?"}
    E -->|No response| E
    E -->|K1 held 3 s| X([Abort and power off])
    B -->|K1 held 3 s| X
    E -->|Short K1| F["Record PASS for this observation"]
    E -->|K2| G["Record FAIL for this observation"]
    F --> H["Advance without reconfirming"]
    G --> H
```

| Printed question | K1 | K2 |
|---|---|---|
| Are all six LEDs ON? | PASS | FAIL |
| Are all six LEDs OFF? | PASS | FAIL |
| Did you hear three short beeps? | PASS | FAIL |
| Did you hear one long beep? | PASS | FAIL |

### Operator printouts

Use the actual six-byte ID from [GPIO initialization](BSP/RD_V2_DeviceBSP.c#L71) on both printouts. The example ID below is illustrative. Use uppercase hexadecimal pairs with spaces, following the [existing receipt byte order](Code/PrintCore.C#L4764) from byte 5 to byte 0.

The first example shows an entire successful session. Print each instruction only when its step begins. If the operator presses K2 for NO on the long beep, that press must not count toward the two fresh K2 presses required at step 4.

```text
================================
         SR588 EMS TEST
================================
        EMS TEST STARTED
--------------------------------
EMS VERSION : V1.0
CHIP ID : F9 43 7D 2B BB 02
--------------------------------
Hold K1 for 3s to abort and
power off. Tap to respond.

1. BUTTON TEST
--------------------------------
Press K1 within 3 seconds
K1 detected .............. PASS

Press K2 within 3 seconds
K2 detected .............. PASS

Button Test .............. PASS

2. LED TEST
--------------------------------
Press K1 to turn ON all LEDs

Are all LEDs ON?
K1 = YES          K2 = NO

LED ON Test .............. PASS

Press K2 to turn OFF all LEDs

Are all LEDs OFF?
K1 = YES          K2 = NO

LED OFF Test ............. PASS

3. BUZZER TEST
--------------------------------
Press K1 for 3 short beeps

Did you hear 3 short beeps?
K1 = YES          K2 = NO

Short Beep Test .......... PASS

Press K2 for 1 long beep

Did you hear 1 long beep?
K1 = YES          K2 = NO

Long Beep Test ........... PASS

4. PRINT SELF TEST
--------------------------------
Double press K2 to print
the self-test report.
```

After the double press, print the EMS report once. The button summary above adds no extra check.

```text
================================
        EMS TEST REPORT
================================
Model                      SR588
EMS Version                 V1.0
Chip ID        F9 43 7D 2B BB 02

K1 Button ............... PASS
K2 Button ............... PASS
LED ON .................. PASS
LED OFF ................. PASS
3 Short Beeps ........... PASS
Long Beep ............... PASS

--------------------------------
Tests Passed               06/06
Tests Failed               00/06
================================

        RESULT : PASSED

================================
       EMS TEST COMPLETE
================================
```

### Example of a failed run

```text
        EMS TEST REPORT
Model                      SR588
EMS Version                 V1.0
Chip ID        F9 43 7D 2B BB 02
--------------------------------
K1 button                  PASS
K2 button                  PASS
All LEDs ON                PASS
All LEDs OFF               FAIL
Three short beeps          PASS
One long beep              PASS
--------------------------------
Tests Passed               05/06
Tests Failed               01/06
RESULT                    FAILED
       EMS TEST COMPLETE
```

### Board checks before release

1. **End of session.** Check steady ON for PASSED and blinking for FAILED or timeout. Verify no repeat print on K2, shutdown after a 3-second K1 hold and a fresh session on power-up.
2. **Traceability.** Compare the actual chip ID and firmware version on both receipts. Verify the pass count includes only the six functional checks.
3. **Board checks.** Verify debounce, prompt visibility and paper feed, recovery after interrupted printing, protection behavior, checksum and production/legacy build compatibility. Test the 300 ms boundary and confirm both sound patterns on hardware.

**Design implications** — A guided implementation needs step tracking, fresh K1/K2 events, coordinated control of LEDs and sound, six session results and ordered printing. Existing GPIO drivers, print buffers, motor control and protection logic can provide the foundation. The six-result verdict covers two key detections and four operator observations only. Test-point voltages and print quality remain separate inspections.
