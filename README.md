# Slice RTDM

Four-channel RTD temperature slice. Four MAX31865 converters read PT100
(or PT1000) sensors in 2-, 3- or 4-wire connection, and an Arduino Nano
reports them over the BREAD bus.

Status: development, G3 r1. Not built or tested.

## Channels

Each channel has two 2-way terminals at the front edge (J2/J3 for channel 1,
J4/J5, J6/J7, J8/J9). The wiring mode is set with four solder jumpers per
channel (JUMP1-JUMP4 on the silk); the channel sheet's note gives the
settings for 2-, 3- and 4-wire. 4-wire is the default.

The reference resistors (Rref1-Rref4) are 430R for PT100. The reading is the
ratio of RTD to Rref, so Rref's tolerance and drift go straight into it: fit a
0.1 %, 25 ppm/C or better part.

## Logic levels and supplies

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

## Nano pins

| Pin | Use |
| --- | --- |
| D2 | E-stop in (bus pin 6, through 1k, 100k to GND) |
| D3, D4 | bus INT, SYNC |
| D5 | status LED (WS2812B-4020) |
| D7, D8, D9, D10 | CS4, CS3, CS2, CS1 |
| D11, D12, D13 | MOSI, MISO, SCK |
| A0, A1, A2, A3 | DRDY1, DRDY2, DRDY4, DRDY3 |
| A4, A5 | bus I2C SDA, SCL |

## E-stop

Bus pin 6 is pulled to ground on the slice, so an open or unplugged line
reads LOW, which is stop. There is no pull-up; firmware must not enable one.

## Parts

The MAX31865 is a single-source specialty part (tier 3): no other RTD
converter fits its footprint and register map. The AP2112K-3.3 is tier 2
(one maker; SOT-23-5 LDOs with the same pinout are close substitutes). The
rest are jellybean parts.

## Documentation

Please refer to the [docs](/docs) for more info.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
