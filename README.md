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

**The board as made reads 4-wire sensors only. A 3-wire sensor needs JUMP1 and JUMP4 closed and
JUMP2 cut on its channel, a 2-wire sensor JUMP3 and JUMP4 closed.** Without that the reading means
nothing: near zero, or undefined with a fault only in a fault-detection cycle.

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
error, and noise on top. This is calculated from the data sheets, not measured:

| Source | Worst case |
| --- | --- |
| Rref, 0.1 % | 0.37 °C |
| Rref drift, 25 ppm/°C over 25 °C | 0.23 °C |
| MAX31865, 5 LSB (offset, full scale and linearity) | 0.17 °C |
| R10-R13, 43 ppm | 0.02 °C |
| R14-R17, with 50 Ω in each lead | 0.01 °C |
| Noise on a single reading, 3 sigma | ±0.34 °C, not in the 0.8 °C |

The converter's noise is 150 µV RMS (data sheet, p. 3), 0.11 °C RMS here. **Average 16 readings:** that
leaves 0.03 °C RMS.

The sensor also heats itself: VBIAS stays on, so a PT100 carries about 3.5 mA all
the time, 1.4 mW at 0 °C and 1.7 mW at 100 °C. In still air that can add some
tenths of a degree, depending on its housing.

A calibration at one temperature removes most of the first row. In 2-wire the leads
add their own resistance: about 2.6 °C too high for each ohm, both leads
counted. Use 3-wire or 4-wire for a long cable. With a PT1000 and 4.3k, R10-R13
add 430 ppm, 0.16 °C at 100 °C: always the same share, so firmware can take it
out by using 4298 Ω for Rref.

### Broken sensor wires

Two 10M resistors per channel pull the converter's sense inputs to its BIAS pin: R10-R13 at RTDIN+,
as the MAX31865 data sheet advises (p. 21), and R14-R17 at RTDIN−. Without them a broken RTD+ or RTD−
wire leaves the input floating, and the reading can look normal.

| Broken wire | Where | What the converter shows |
| --- | --- | --- |
| RTD+ | 3-wire, 4-wire | climbs to full scale: D7 within 2.7 s |
| RTD− | 4-wire | falls to zero: D6 within 0.7 s |
| FORCE+ or FORCE−, or the single wire of a 3-wire or 2-wire sensor | all | no current flows and the reading is undefined: D5, only in a fault-detection cycle |

The times are calculated for a PT100 from −200 °C to 850 °C, with the thresholds below and up to 14 nA of
input leakage of either sign, the data sheet's limit at 100 °C. Firmware must:

- set the High Fault Threshold registers (03h, 04h) at start: they power up at
  FFFFh, full scale itself. E830h is 390 Ω, about 850 °C. Set it just above the sensor's own
  range: on a humid board an open RTD+ can stop short of 390 Ω.
- set the Low Fault Threshold registers (05h, 06h) too: they power up at 0000h, which trips only
  at code 0, so leakage can hide it. 05F4h is 10 Ω, below a PT100 at −200 °C (18.5 Ω). Set it just
  under the sensor's own range: with both RTD wires open the reading can stop just above 10 Ω.
- keep VBIAS on all the time, and ignore readings for the first 3 s. If VBIAS
  is switched on only for each reading, the 10M has no time to act.
- test the fault bit (bit 0 of the RTD LSB register, 02h) on every reading, and
  then bits D7 (RTD High) and D6 (RTD Low) of the Fault Status register (07h). Treat either as a
  broken sensor, not as a temperature. D7 also reports an open RTD, D6 a shorted one. The fault
  bits stay set until firmware writes 1 to bit 1 (Fault Status Clear) of the
  configuration register.
- run a fault-detection cycle about once a second, and test D5: only it finds a broken FORCE wire. It
  does not find a broken RTD wire, because the current path is whole then. **The cycle ends auto
  conversion.** Set it again, with the 3-wire and filter bits, wait 5 time constants plus 1 ms and one
  conversion (66 ms at 50 Hz), and use only readings after that. Otherwise the last value stays, with
  no fault.
- read back the Configuration register (00h) and the four threshold registers (03h to 06h) about once a
  second, and set the converter up again if one differs. If only the 3.3 V rail dips under about 2.3 V,
  a converter loses its setup while the Nano runs on: VBIAS is off and no threshold trips.

### Isolation

There is none. The four channels share the board's ground and the bus ground:
use sensors whose element is insulated from the sheath. The converter's sensor
inputs survive ±45 V. **Never connect a sensor that can touch mains.**

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP | E-stop input, LOW = stop, through the buffer U9 |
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
- Hand parts: A1 (Arduino A000005), D1, J1 (Sullins PPTC101LGBN-RC) and J2-J9 (4UCON 19963),
  all on the front.
- Tested: none recorded.
- Known issues: none open.

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

Firmware: only a bench test sketch, a PlatformIO project in `firmware/`. Once a
second it prints the resistance and the fault byte of each channel, for the steps of
[docs/testing.md](docs/testing.md). It computes no temperature, does not average, and
does not look for a broken FORCE wire. It has not run on hardware.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U9 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

Bus pin 6 is pulled to ground on the slice, so an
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
