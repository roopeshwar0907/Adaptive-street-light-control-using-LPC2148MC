# Adaptive Street Light Control Using Time and Environmental Illumination

This embedded-systems project demonstrates automatic streetlight control using the **LPC2148 microcontroller**, its **Real-Time Clock (RTC)**, and an **LDR sensor**. The RTC defines the permitted operating period, while the LDR provides an indication of ambient illumination. The controller uses both inputs to operate a streetlight indicator.

The current implementation uses a fixed operating period and a fixed ADC-voltage threshold. The source code and circuit configuration should be verified before testing.

## Contents

1. [Overview](#overview)
2. [System architecture](#system-architecture)
3. [Problem and objectives](#problem-and-objectives)
4. [How the system works](#how-it-works)
5. [Control logic and flowchart](#control-logic-and-flowchart)
6. [Hardware and software requirements](#hardware-and-software)
7. [Connections and reference illustrations](#connections-and-reference-illustrations)
   - [LCD display and wiring](#lcd-8-bit-mode)
   - [LDR and ADC](#ldr--adc)
   - [4×4 keypad matrix](#keypad)
   - [Streetlight LED, EINT0, and RTC](#streetlight-indicator-and-interrupt-button)
8. [Repository layout](#repository-layout)
   - [Source file responsibilities](#Source-file-responsibilities)
10. [Build with Keil µVision](#build-the-project-with-keil-µvision)
11. [ Flash Magic Tool Configuration & Programming Steps](#Flash-Magic-Tool-Configuration-&-Programming-Steps)
12. [System operation and RTC editing](#operating-the-system)
13. [Example operating scenarios](#example-scenarios)
14. [Proteus simulation](#proteus-simulation)
15. [Implementation notes and limitations](#implementation-notes-and-limitations)
16. [Troubleshooting](#troubleshooting)
17. [Future Enhancements](#Future-Enhancements)
18. [Applications](#applications)
19. [Author and Contributions](#author-and-contributions)

## Overview

Conventional streetlights often follow a fixed schedule. That schedule cannot account for changing daylight conditions: it may switch lights on while it is still bright, or leave them off after it has become dark.

This project combines two inputs:

- **RTC:** supplies the current time and defines the permitted operating period.
- **LDR:** senses ambient illumination through a voltage-divider circuit connected to an ADC input.

The LPC2148 reads both inputs and drives an LED that represents the streetlight. An LCD displays system information, and a keypad can be used to edit RTC fields.

**In short:** the RTC decides *when* the output may operate; the LDR decides *whether* illumination is needed.

## System architecture

The system has three functional sections: inputs, processing, and outputs. The RTC supplies time information, the LDR provides an analog light-level signal, and the keypad/button provide user input. The LPC2148 reads these inputs, applies the time and illumination conditions, and updates the streetlight output and LCD.

<img width="1535" height="1024" alt="image" src="https://github.com/user-attachments/assets/8019c604-e7ca-46d3-8263-d44bcef3f1b2" />

### Project explanation

The controller first checks whether the current RTC hour is within the configured night-time window. If it is, the LPC2148 reads the LDR voltage through its ADC and compares that reading with a threshold. When both conditions are met, it turns on the active-low LED output; otherwise, it keeps the output off. The LCD shows system readings, and the keypad can be used to adjust the RTC time.

This is a prototype demonstrating time-based control combined with sensor feedback. The schedule and light threshold are fixed in the current implementation, so the system does not calculate sunrise or sunset automatically.

## Problem and objectives

The project addresses unnecessary streetlight operation when ambient illumination is sufficient. It evaluates both the time of day and the measured light level before changing the output state.

The project objectives are to:

- Read time from the LPC2148 RTC.
- Measure an LDR voltage using the microcontroller ADC.
- Control a streetlight indicator according to time and ambient light.
- Display time, LDR voltage, and output status on a 16×2 LCD.
- Use a 4×4 keypad to edit RTC hours, minutes, and seconds.
- Use an external interrupt to enter RTC editing mode.
- Limit keypad waiting time using Timer0.

## How it works

### 1. Time monitoring

The RTC maintains the current time. The firmware allows streetlight operation from **18:00 through 06:59** (6:00 PM through 6:59 AM), based on the hour field. The schedule is currently fixed in the source code; it is not a user-configurable schedule.

### 2. Ambient-light measurement

The LDR and a resistor form a voltage divider. Its analog output is read by ADC0 channel 1 in the described source configuration. The ADC result is 10-bit, so the nominal voltage calculation is:

```text
V_ADC = (ADC_result × 3.3) / 1023
```

The 3.3 V value assumes the ADC reference/input range used by the board. Confirm the actual board specifications and ensure the ADC pin voltage never exceeds its permitted range.

### 3. Output control

The firmware checks the time window and compares the measured voltage with a threshold of **1.9 V**. In the described LDR circuit, the LED is expected to turn on when the voltage is above that threshold during the permitted hours. The LED output is active-low: clearing P0.0 turns it on, and setting P0.0 turns it off.

The exact relationship between light level and voltage depends on how the LDR voltage divider is wired. Verify it on the actual circuit rather than assuming that darkness always produces a higher voltage.

## Control logic and flowchart

The described logic in `led_status.c` is:

```c
if (((HOUR > 17) || (HOUR < 7)) && (adc_val > 1.9))
{
    IOCLR0 = (1 << 0);   // LED ON: active-low output
}
else
{
    IOSET0 = (1 << 0);   // LED OFF: active-low output
}
```

| Condition | Expected LED state |
|---|---|
| Hour is 18–23 or 0–6, and ADC voltage is above 1.9 V | ON |
| Outside that time window | OFF |
| ADC voltage is 1.9 V or below | OFF |

The threshold is a starting value from the current implementation. Calibrate it for the chosen LDR, resistor values, board, and environment.

### Main control flow

<img width="1408" height="768" alt="image" src="https://github.com/user-attachments/assets/e000e088-023e-4204-857b-fcf3a9041e2e" />


The overall sequence is: initialize the LPC2148 peripherals (RTC, ADC, LCD, keypad, Timer0, and EINT0); read and display the RTC time; check for an EINT0 edit request; read the LDR through the ADC; evaluate the time window and light threshold; set the LED; then repeat the main loop.

The RTC-edit request is handled separately: pressing the EINT0 button sets a flag, the main loop detects it, and the keypad routine lets the user select and enter an RTC field. Timer0 limits the wait for keypad input.

## Hardware and software

### Hardware

| Component | Function |
|---|---|
| LPC2148 development board | Microcontroller platform |
| LDR and resistor | Ambient-light sensing voltage divider |
| 16×2 LCD | Displays time, sensor voltage, and output status |
| 4×4 matrix keypad | RTC time adjustment |
| LED | Streetlight output indicator |
| Push button | Requests RTC editing mode through EINT0 |
| 32.768 kHz crystal | RTC clock source, where required by the board |
| RTC backup cell | Maintains RTC operation when the main supply is removed, if supported |
| Power supply and jumper wires | Power and circuit interconnections |

The RTC backup cell does **not** power the whole development board. Refer to the board documentation for its exact crystal and backup-supply connections.

### Software and tools

| Tool | Purpose |
|---|---|
| Keil µVision | Edit and build Embedded C firmware |
| LPC2148 device support | Device headers, startup, and target configuration |
| Flash Magic | Program the generated HEX file over the supported interface |
| Proteus Design Suite | Circuit simulation, where the required device model is available |

## Connections and reference illustrations

These connections reflect the configuration described for the source code. Confirm them against the actual board and schematic before applying power. The diagrams in this README are explanatory illustrations, not photographs of the exact assembled hardware; use the pin tables and source definitions for wiring.

### LCD, 8-bit mode

The LCD is used to present the RTC time, LDR voltage, and streetlight status. The illustration below is a visual example; the actual displayed text depends on the firmware.

<img width="515" height="388" alt="image" src="https://github.com/user-attachments/assets/098dbcde-bac4-4fe0-aedf-6c0d41ac9940" />

| LCD signal | LPC2148 pin |
|---|---|
| D0–D7 | P0.8–P0.15 respectively |
| RS | P0.16 |
| RW | P0.17 |
| EN | P0.18 |

### LDR / ADC

| Signal | LPC2148 pin |
|---|---|
| LDR voltage-divider output | P0.28 / AD0.1 |

**Important:** The project notes say the Proteus schematic currently connects the LDR to **P0.27 / AD0.0**, while the source initializes **ADC0 channel 1** (P0.28 / AD0.1). Make the source and schematic agree before testing. The ADC pin must receive a safe voltage within its specified input range.

### Keypad

The 4×4 keypad provides input for the RTC editing menu. The row and column labels below follow the connection mapping described for this project; confirm the scan order and key mapping against the firmware and the keypad module.

<img width="515" height="388" alt="image" src="https://github.com/user-attachments/assets/125b6ef9-4e08-484a-b92f-6e1f03cf12f7" />

| Keypad signal | LPC2148 pin |
|---|---|
| Row 0–3 | P1.16–P1.19 respectively |
| Column 0–3 | P1.20–P1.23 respectively |

### Streetlight indicator and interrupt button

| Signal | LPC2148 pin | Notes |
|---|---|---|
| Streetlight LED | P0.0 | Active-low: `IOCLR0` ON, `IOSET0` OFF |
| EINT0 button | P0.1 | External interrupt requests RTC editing mode |

### RTC

The RTC uses a 32.768 kHz crystal and may use a backup supply, depending on the development board design. Follow the board documentation for the exact pins and components.

## Repository layout

```text
Adaptive-Street-Light-Control/
├── README.md
├── Documentation/
│   └── Adaptive Street Light Control Using Time and Environmental Illumination.pdf
└── Source_Code/
    ├── adc.c                 ├── adc.h
    ├── adc_defines.h         ├── defines.h
    ├── delay.c               ├── delay.h
    ├── edit.c                ├── edit.h
    ├── eint.c                ├── eint.h
    ├── kpm2.c                ├── kpm.h
    ├── kpm_defines.h         ├── lcd.c
    ├── lcd.h                 ├── lcd_definesh.h
    ├── led_status.c          ├── led_status.h
    ├── maiin.c               ├── rtc.c
    ├── rtc.h                 ├── rtc_defines.h
    ├── timer.c               ├── timer.h
    ├── timer_defines.h       └── types.h
```

### Source file responsibilities
| File / module | Purpose |
|---|---|
| `maiin.c` | Main program flow and peripheral initialization calls |
| `defines.h` | Common project definitions |
| `types.h` | Type definitions used by the project |
| `delay.c`, `delay.h` | Delay function implementation and declarations |
| `edit.c`, `edit.h` | RTC editing menu logic |
| `eint.c`, `eint.h` | External interrupt configuration and service routine |
| `funs.c`, `funs.h` | Supporting project functions |
| `kpm2.c`, `kpm.h`, `kpm_defines.h` | Keypad scanning and keypad definitions |
| `lcd.c`, `lcd.h`, `lcd_definesh.h` | LCD interface and definitions |
| `ledstatus.c`, `ledstatus.h`, `led_status.h` | LED status control interface |
| `FILES` | Existing file included in the CODE directory |

The filenames above follow the supplied project notes. In particular, verify whether `maiin.c` and `lcd_definesh.h` are intentional filenames before adding them to a Keil project; avoid renaming files unless you also update project references and includes.

## Build the Project with Keil µVision

Follow these steps to compile the firmware for the LPC2148.

### Step 1: Open Keil µVision
Launch Keil µVision on your computer.

### Step 2: Create a New Project
1. Select **Project → New µVision Project**.
2. Choose a project folder and enter a project name.
3. Select the appropriate **LPC2148** device.
4. Add the required startup file if Keil prompts you.

### Step 3: Add the Source Files
Add the project `.c` files to the Keil target, including the main file (`maiin.c`, as named in the supplied folder listing):

- `maiin.c`
- `adc.c`
- `rtc.c`
- `lcd.c`
- `kpm2.c`
- `timer.c`
- `eint.c`
- `led_status.c`
- `edit.c`
- `delay.c`

### Step 4: Add the Header Files
Confirm that all required `.h` files are in the project directory or included in the compiler's include path.

### Step 5: Configure the Target
Configure the target to match the development board. The supplied notes assume a **12 MHz external oscillator**, **60 MHz CPU clock**, and **15 MHz peripheral clock**. Verify these values against the board and firmware clock configuration.

### Step 6: Enable HEX File Generation
In the target output settings, enable HEX-file generation if it is not already enabled.

### Step 7: Build the Project
Click **Build** or press **F7**. Review the build output and resolve any errors or warnings.

If the project is configured correctly, Keil should generate the output files, including a HEX file when HEX generation is enabled. This repository description does not imply that a prebuilt HEX file or Keil project file is included.

## Flash Magic Tool Configuration & Programming Steps

The exact settings depend on the development board and its boot/programming interface. The image below is a reference for the Flash Magic setup; select the HEX file generated for your own build and use the COM port, oscillator value, and baud rate specified for your board.

<img width="508" height="488" alt="image" src="https://github.com/user-attachments/assets/acc4a116-d2b2-4899-820b-e27be01f987b" />


The supplied screenshot shows LPC2148, COM1, 7200 baud, a 12 MHz oscillator setting, and the ISP interface. These are values shown in that example only; use the settings required by your board and computer. The screenshot also shows **Erase all Flash + Code Rd Prot** selected. This option erases existing flash contents, so select it only when appropriate. The HEX path visible in the screenshot is an example—always select the HEX file built for this project.

1. Connect the board using its supported programming interface (for example, UART).
2. Open Flash Magic and choose the correct LPC2148 device and COM port.
3. Set the baud rate and communication options required by the board.
4. Select the HEX file produced by Keil.
5. Choose the required erase/program options and start programming.
6. Wait for Flash Magic to report completion, then reset or power-cycle the board as instructed by the board documentation.

If programming fails, check the selected COM port, UART wiring, boot mode, and device-specific Flash Magic settings.

## Operating the system

After power-up, the firmware initializes the LCD, RTC, ADC, and output. It repeatedly reads the sensor and checks the configured time window. The LCD is intended to show the current time, LDR voltage, and streetlight status.

### Editing RTC time

1. Press the button connected to EINT0.
2. The interrupt service routine sets a flag; the main program detects it and enters the RTC edit routine.
3. Use the keypad menu described in the source: `1` for hours, `2` for minutes, `3` for seconds, and `4` to exit.
4. Enter a valid value. The described valid ranges are hours `0–23`, minutes `0–59`, and seconds `0–59`.

Timer0 is used by the keypad code to limit the wait for a key press; the supplied notes describe a 10-second timeout. Check the firmware for the exact key mapping and timeout behavior. The new reference describes EINT0 on P0.1 with falling-edge triggering; confirm the interrupt configuration and button wiring in the actual source and board before relying on that detail.

<img width="321" height="284" alt="image" src="https://github.com/user-attachments/assets/b987e69c-62e6-4444-b36d-1dedc10e455d" />

```text
Press EINT0 button -> interrupt sets request flag -> main loop detects flag
       -> keypad menu: 1 = hours, 2 = minutes, 3 = seconds, 4 = exit
       -> enter value -> validate range -> update selected RTC field
```

The current workspace contains the Flash Magic screenshot you supplied, but not separate LCD, keypad-matrix, RTC-editing, or RTC hardware photographs. The LCD and keypad pin tables are retained in the Connections section. If you provide those images, they can be inserted into the corresponding sections without changing the tables.

## Example scenarios

These examples assume the LDR circuit produces a voltage above 1.9 V in darkness and at or below 1.9 V in sufficiently bright conditions.

| Situation | Time window? | Ambient condition | Expected output |
|---|---:|---|---|
| 6:30 PM, still bright | Yes | Bright / voltage ≤ 1.9 V | OFF |
| 7:30 PM, dark | Yes | Dark / voltage > 1.9 V | ON |
| 6:00 AM, bright | Yes | Bright / voltage ≤ 1.9 V | OFF |
| 7:00 AM, dark | No | Dark | OFF |
| 2:00 PM, dark | No | Dark | OFF |

## Proteus simulation

The project notes describe a Proteus 7.7 schematic using **LPC2138 as a simulation substitute** because an LPC2148 model was not available in that setup. The physical target remains LPC2148; a substitute simulation model does not guarantee identical behavior.

Use the simulation to check basic wiring and observe the ADC/output response. Adjust the simulated LDR illumination or voltage-divider resistance and compare the displayed voltage with the configured threshold. Before running, ensure the schematic ADC connection matches the source configuration: **P0.28 / AD0.1** for ADC0 channel 1, unless the firmware is deliberately changed to use another channel.

## Implementation notes and limitations

The current implementation, as described in the supplied project information:

- Calls `Init_adc(1)` to select ADC0 channel 1.
- Samples the ADC when the main loop calls `led_status()`; no fixed periodic sampling interval is described.
- Uses a fixed 1.9 V threshold and a fixed hour-based operating window.
- Uses P0.0 as an active-low streetlight output.
- Uses EINT0 to request RTC editing, with the main loop handling the edit flow.
- Uses Timer0 for keypad input timeout.
- Allows RTC hour, minute, and second editing, but does not provide a keypad menu to change the streetlight schedule.

**Logic verification:** The example condition shown above uses `&&` (logical AND), so both the time-window test and the ADC threshold test must be true for the LED to turn on. The newly supplied reference text describes the source condition as OR in one place, which conflicts with that code example and with the stated intended behavior. Check the actual expression in `led_status.c` (or the corresponding LED-control source file in the repository) before the hardware demonstration, then update this README to match the code that is actually built.

The following are **not described as implemented** in the supplied source notes: automatic sunrise/sunset calculation, an adjustable operating schedule, a buzzer, wireless/mobile monitoring, or burst-mode ADC sampling. The project adapts to the measured illumination only within its fixed RTC window.

## Troubleshooting

| Symptom | Checks |
|---|---|
| LCD is blank | Check LCD power, contrast, RS/RW/EN, data wiring, and initialization. |
| RTC time does not advance | Check RTC initialization, the 32.768 kHz crystal, and board clock configuration. |
| RTC loses time after power-off | Check whether the board supports RTC backup and whether its backup supply is connected and functional. |
| ADC reading does not change | Verify the LDR divider and confirm the source and schematic use the same ADC pin/channel. |
| LED stays OFF | Check the RTC hour, displayed ADC voltage, threshold, and active-low wiring. |
| LED stays ON | Check whether the measured voltage remains above 1.9 V during the permitted hours; calibrate the divider and threshold. |
| Keypad does not respond | Verify the row/column connections and the keypad scan configuration. |
| RTC edit button does not work | Check the P0.1/EINT0 connection, interrupt configuration, and button wiring. |
| Keypad input times out | Check keypad scanning and Timer0 configuration. |
| Flash programming fails | Verify COM port, UART connection, boot mode, target selection, and Flash Magic settings. |

## Future Enhancements

- Calibrate the light threshold through a keypad menu.
- Add configurable operating hours.
- Add hysteresis with separate ON and OFF thresholds to reduce switching near the threshold.
- Control multiple streetlight outputs.
- Measure and display energy use.
- Add sensor fault detection for disconnected or implausible readings.
- Add a communication module for remote monitoring.
- Explore location-aware sunrise/sunset scheduling as a separate extension.

## Applications

The underlying idea can be applied to outdoor lighting in streets, campuses, parking areas, residential spaces, gardens, pathways, and industrial sites. This project is a prototype and should not be treated as a mains-ready streetlight controller without suitable electrical isolation, protection, and safety engineering.

## Author and Contributions

**Gandla Roopeshwar**  

Embedded Systems | ARM7 | Embedded C | Microcontrollers | IoT

LinkedIn: [linkedin.com/in/gandla-roopeshwar](https://www.linkedin.com/in/gandla-roopeshwar/)
