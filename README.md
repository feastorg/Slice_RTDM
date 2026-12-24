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

The wiring mode is set with four solder jumpers per channel, JUMP1–JUMP4. The
silk numbers them 1 to 4 on every channel, with the three settings at the top
of the board. They are JP1–JP4 on channel 1, JP9–JP12 on channel 2,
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

### Accuracy

With a PT100 at 100 °C, the board adds at most 0.8 °C before the sensor's own
error. This is calculated from the data sheets, not measured:

| Source | Worst case |
| --- | --- |
| Rref, 0.1 % | 0.37 °C |
| Rref drift, 25 ppm/°C over 25 °C | 0.23 °C |
| MAX31865, 5 LSB (offset, full scale and linearity) | 0.17 °C |
| R10-R13, 43 ppm | 0.02 °C |

The sensor also heats itself: VBIAS stays on, so a PT100 carries about 3.5 mA all
the time, 1.4 mW at 0 °C and 1.7 mW at 100 °C. In still air that can add some
tenths of a degree, depending on its housing.

A calibration at one temperature removes most of the first. In 2-wire the leads
add their own resistance: about 2.6 °C too high for each ohm, both leads
counted. Use 3-wire or 4-wire for a long cable. With a PT1000 and 4.3k, R10-R13
add 430 ppm, 0.16 °C at 100 °C: always the same share, so firmware can take it
out by using 4298 Ω for Rref.

### Broken sensor wires

R10-R13 (10M) pull each RTDIN+ to the converter's BIAS pin, as the MAX31865
data sheet advises (p. 21). Without them, a broken RTD+ wire leaves the input
floating in 3-wire and 4-wire, and the reading can look normal.

With them, the reading climbs to full scale. Cl and the 10M give 1 s, so a
PT100 between 0 and 100 °C takes 1.1 to 1.6 s from the break, and one at
−200 °C about 4 s (calculated). Firmware must:

- set the High Fault Threshold registers (03h, 04h) at start: they power up at
  FFFFh, full scale itself. E830h is 390 Ω, about 850 °C, and trips within
  2.3 s at any temperature. Use less if the sensor's range is smaller.
- keep VBIAS on all the time, and ignore readings for the first 3 s. If VBIAS
  is switched on only for each reading, the 10M has no time to act.
- test the fault bit (bit 0 of the RTD LSB register, 02h) on every reading, and
  then bit D7 (RTD High) of the Fault Status register (07h). Treat it as a
  broken sensor, not as a temperature. D7 also reports an open RTD. The fault
  bits stay set until firmware writes 1 to bit 1 (Fault Status Clear) of the
  configuration register.
- not rely on the fault-detection cycle (D5 to D3) for this wire: the current
  path is whole, so those tests pass.
- run that cycle now and then for a broken FORCE+ wire (D5). R10-R13 do not
  cover it: no current flows then, and the reading is undefined.

### Isolation

There is none. The four channels share the board's ground and the bus ground:
use sensors whose element is insulated from the sheath. The converter's sensor
inputs survive ±45 V. **Never connect a sensor that can touch mains.**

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

**Do not plug USB into a Slice that sits in an unpowered Loaf.** USB feeds the
Nano's +5V. From there current runs back through the buck (L1, then U1's
internal switch) onto the +12V bus, at about 4 V by calculation. Every Slice in
the Loaf shares that bus, so one laptop port may try to power them all. Power
the Loaf first, or take the Slice out.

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
