# RTD Temperature Measurement (RTDM)

Four-channel RTD temperature slice. Four MAX31865 converters read PT100
(or PT1000) sensors in 2-, 3- or 4-wire connection, and an Arduino Nano
reports them over the BREAD bus.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_RTDM/)

## Connections

Each channel has two 2-way screw terminals (3.5 mm) on the right-hand
(front) edge. From the top of that edge down:

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J9 | CH4: RTD- / FORCE- | channel 4: pin 1 RTD−, pin 2 FORCE− |
| J8 | CH4: FORCE+ / RTD+ | channel 4: pin 1 FORCE+, pin 2 RTD+ |
| J7 | CH3: RTD- / FORCE- | channel 3: pin 1 RTD−, pin 2 FORCE− |
| J6 | CH3: FORCE+ / RTD+ | channel 3: pin 1 FORCE+, pin 2 RTD+ |
| J5 | CH2: RTD- / FORCE- | channel 2: pin 1 RTD−, pin 2 FORCE− |
| J4 | CH2: FORCE+ / RTD+ | channel 2: pin 1 FORCE+, pin 2 RTD+ |
| J3 | CH1: RTD- / FORCE- | channel 1: pin 1 RTD−, pin 2 FORCE− |
| J2 | CH1: FORCE+ / RTD+ | channel 1: pin 1 FORCE+, pin 2 RTD+ |

The back silkscreen names every terminal. The front has no room beside the
terminals: it marks each channel, with the order of its four wires at the
top.

The wiring mode is set with four solder jumpers per channel, JUMP1–JUMP4 (labelled on
the silk beside channel 1): JP1–JP4 on channel 1, JP9–JP12 on channel 2,
JP5–JP8 on channel 3 and JP13–JP16 on channel 4. The channel sheet's note
gives the settings:

| Mode | JUMP1 | JUMP2 | JUMP3 | JUMP4 | Change from the board as made |
| --- | --- | --- | --- | --- | --- |
| 4-wire (default) | open | closed | open | open | none |
| 3-wire | closed | open | open | closed | bridge JUMP1 and JUMP4, cut JUMP2 |
| 2-wire | open | closed | closed | closed | bridge JUMP3 and JUMP4 |

| Mode | Sensor wires |
| --- | --- |
| 4-wire | one on each terminal: a pair from one end of the RTD on FORCE+ and RTD+, the other pair on FORCE− and RTD− |
| 3-wire | the matching pair (same end of the RTD) on FORCE+ and RTD+, the single wire on RTD− or FORCE− |
| 2-wire | one on FORCE+ or RTD+, the other on RTD− or FORCE− |

JUMP4 joins RTD− to FORCE−, which 3-wire and 2-wire need (MAX31865 data sheet,
p. 24). For 3-wire, cut JUMP2 before power-up: with JUMP1 bridged it would short
FORCE+ to GND. Firmware must also set the converter's 3-wire bit (configuration
register, D4), and clear it for 2-wire and 4-wire.

The board is made for PT100: the reference resistors (Rref1-Rref4) are 430R and
the input filter capacitors (Cl1-Cl4) are 100 nF. For PT1000, fit 4.3k and
10 nF. The reading is the ratio of RTD to Rref, so Rref's tolerance and drift go
straight into it: fit a 0.1 %, 25 ppm/C or better part.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP | E-stop input, LOW = stop (bus pin 6, through 1k, 100k to GND) |
| D3, D4 | INT, SYNC | bus INT, SYNC |
| D5 | LED | status LED (WS2812B-4020) |
| D7, D8, D9, D10 | CS4, CS3, CS2, CS1 | converter chip selects |
| D11, D12, D13 | MOSI, MISO, SCK | SPI to the converters |
| A0, A1, A2, A3 | DRDY1, DRDY2, DRDY4, DRDY3 | converter data-ready |
| A4, A5 | I2C_DAT, I2C_CLK | bus I2C SDA, SCL |

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / RTD
  Measurement / SLC_RTDM / G3 r1 12-2026".
- Assembly: solder D1 after the JLC panel's rails are off and the edge is
  sanded; a break-off tab sits partly in front of it.
- Tested: none recorded.
- Known issues: none open.

## Use

Firmware: none yet (`firmware/` is empty). Firmware for this board reads
the e-stop (D2 on a Nano) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board. Bus pin 6 is pulled to ground on the slice, so an
open or unplugged line reads LOW, which is stop.

### Logic levels and supplies

- The MAX31865s run at 3.3 V from U8, an AP2112K-3.3 fed from +5V. The
  Nano's 3V3 pin is not used.
- U2 (SN74LVC245A at 3.3 V) shifts CS1-4, MOSI and SCK down from the Nano.
- U7 (SN74AHCT245 at 5 V) shifts MISO and DRDY1-4 up to the Nano.
- Until the Nano's setup runs, its pins are inputs: 100k pull-ups hold CS1-4
  high (every converter deselected), 100k pull-downs hold MOSI and SCK low,
  and a 100k pull-down holds the shared MISO line low when no converter
  drives it.
- FB1-FB4 are 0R links from +3.3V to each converter's VDD; a ferrite bead can
  replace one if VDD noise is ever measured.

### Parts

The MAX31865 is a single-source specialty part (tier 3): no other RTD
converter fits its footprint and register map. The AP2112K-3.3 is tier 2
(one maker; SOT-23-5 LDOs with the same pinout are close substitutes). The
rest are jellybean parts.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
