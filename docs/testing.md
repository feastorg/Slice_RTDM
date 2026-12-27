---
title: "Testing Instructions"
description: "First power-up and first checks for the RTD slice."
---

# Testing

The board is not built, so nothing has been measured. Values marked "calculated" are mine. Steps 3 and 6 to
11 use the **test sketch** in `firmware/`. Once a second and for each channel it prints register 00h, the
resistance and the fault byte, register 07h. How to load it, and its lines, are in
[Test sketch](#test-sketch).

- **You need:** a bench supply with a current limit, a multimeter, an oscilloscope, a 100 Ω resistor (0.1 %
  if you can, else 1 %), two short wires, ice water, and a Loaf with an
  [e-stop chain](https://github.com/feastorg/Loaf_x004/blob/main/docs/controller-wiring/index.md#e-stop).
  The chain's 5 V comes from a Pi, a USB charger or the second bench supply, minus to the Loaf's GND. For
  step 10: a 4-wire PT100, its element insulated from the sheath.
- **Nothing on the board gets hot or moves:** the board has no outputs. What you can destroy is the board,
  with a reversed supply.
- **"Switch on"** means: the Loaf's 12 V, then USB. **"Switch off"** means: USB out, the 12 V off, then wait
  until the Nano's 5V pin reads below 1 V.
- **If something smokes or gets hot: the 12 V first, at the supply's output switch, then USB.**

## Before power

1. The Nano is out of its socket. Look at the board:
   - U1's pin 1, at the `*` on the back, is wetted to its pad: with that joint open, +5V can rise far above
     5 V.
   - U2 to U8 on the front: no solder bridges. The wire openings of J2 to J9 face the board edge.
   - The jumpers of each channel are as made: 2 is closed, and 1, 3 and 4 are open. That is for 4-wire
     sensors.
2. Measure resistance, the red lead on the first point. +5V is the Nano's 5V hole (right row, fourth from
   the top), and GND the second hole of that row. +3.3V is the end of C15 nearer U8.
   - J1 pin 2 (12V) to pin 1 (GND), +5V to GND, +3.3V to GND: all climb while the capacitors charge, and end
     well above 100 Ω. Near 0 is a short: find it before any power.
   - U1 pin 1 to +5V: below 1 Ω. If not: solder it again. A probe can hide an open joint.
3. Plug the Nano, still off the board, into USB, load the test sketch and open the monitor. It prints four
   lines a second. What stands in them means nothing yet, as nothing is connected. If no lines come: do not
   fit this Nano. Either way close the monitor and unplug USB.

## First power

4. Lay the board on something that does not conduct. Nothing on J2 to J9, and not in the Loaf. Bench supply
   at 12 V, limit 0.1 A, output off: plus to J1 pin 2 or 9 (12V), minus to pin 1, 5 or 10 (GND). Pin 1 is
   the top one, by the gear logo. Pin 3, beside pin 2, is the bus clock: 12 V must not touch it. **Check the
   polarity twice: nothing protects this board from a reversed supply.**
   - Output on. It shows less than 20 mA (calculated), +5V reads 4.9 to 5.1 V, and +3.3V reads 3.2 to 3.4 V.
   - +5V from 5.1 to 5.3 V: write it down and go on. U1's sheet gives no limit for so small a load. Anything
     else: output off, back to step 1.
   - Either way output off, and take the leads off J1.

## USB and 12 V together

5. Fit the Nano, USB at the edge with D1: turned round, it puts +5V on a wrong pin. Loaf off, no other Slice
   in it, the slot guide on: seat the board. Connect the e-stop chain, and switch its 5 V on.
   - Oscilloscope tip on the Nano's 5V pin, its ground on the GND pin two above. That ground is earthed:
     never put it on +5V or 12 V.
   - Loaf supply 12 V, 0.5 A limit, plug centre positive (measure). **This once** USB in first, then 12 V.
   - The peak on +5V stays under 5.5 V. If not: 12 V off, USB out, and do not go on. Either way switch off
     and take the oscilloscope off.

## Functions

6. The stop released, nothing on J2 to J9. Switch on. D1 is blue for a second, then green. All four channels
   show `00h:C0`: that converter answers and has kept its setup. The resistances mean nothing yet.
   - `00h:00` or `00h:FF`, with `converter silent or reset`, on all four: check U2, U7 and +3.3V. On one:
     check that converter: U3, U5, U4 and U6 for channels 1 to 4, in this order. If it comes once and then
     `C0` again, that converter lost its supply for a moment: check U8 and +3.3V.
   - Channels that change between a resistance and `converter silent or reset`: a chip select is bridged or
     stuck LOW, and two converters answer at once. Check U2 and the pins of U3 to U6.
7. A known resistance. Switch off. On channel 1, the lowest two terminals: the 100 Ω from FORCE+ to FORCE−,
   a wire from FORCE+ to RTD+, and one from FORCE− to RTD−. The order from the top is FORCE−, RTD−, RTD+,
   FORCE+. Switch on, and wait 3 s: 98.5 to 101.5 Ω with a 1 % resistor (calculated), 99.4 to 100.6 Ω with a
   0.1 % one, and `fault:00`. No other channel shows that. If another one does: do not use the board, and
   open an issue. If the value is wrong: check the wires, then Rref and jumper 2 of that channel.
8. A broken wire, still on channel 1. Pull the wire out of RTD+: within 3 s the resistance climbs to full
   scale and the fault byte is `80` or more. Put it back, then pull the one out of RTD−: the resistance
   falls to near 0, and the fault byte has `40` in it. If a normal value stays: check R10 for RTD+ and R14
   for RTD−. Put the wire back: fault `00` again.
   - Then switch off and repeat steps 7 and 8 on channels 2, 3 and 4 (R11 and R15, R12 and R16, R13 and
     R17).

## E-stop

9. The Nano's D2 pin (left row, fifth from the top) to GND reads above 4 V with the stop released, and below
   0.5 V with it pressed. The lines go on. The board has no outputs, so a stop only shows: D1 is red while
   the stop is pressed and green when it is released. If D2 does not follow: check U9 and R1.

## At its limits

10. Switch off. The PT100 on channel 1: the two wires of one end on FORCE+ and RTD+, the two of the other
    end on FORCE− and RTD−. Your meter finds the pairs: a few ohm at most within a pair, about 110 Ω between
    them. Switch on. Stirred ice water: 99.4 to 100.6 Ω. Boiling water at sea level: 137.7 to 139.3 Ω
    (calculated, for a class B sensor). If not: check the pairs, then try the 100 Ω again. Boiling water
    scalds. Keep it below and away from the board, and let the sensor's cable hang lower than the terminals.
11. Switch off, put the 100 Ω back on channel 1 as in step 7, and close the case. After 30 minutes switched
    on it still reads within 0.3 Ω of step 7. If not: write it down, and check Rref1 and the resistor's own
    drift. Then switch off and take the resistor off.

**A board that passes this page is still not ready for a real measurement: the test sketch is all the
firmware there is.** The product's must also find a broken FORCE wire, as the
[README](../README.md#broken-sensor-wires) says: this page does not test it. A 2-wire or 3-wire sensor needs
other jumpers first. Also not tested: DRDY1 to DRDY4, INT, SYNC and the bus.

## Test sketch

It is in `firmware/`. Load it with the Nano on the desk, from the repo's root: `pio run -d firmware -t upload`,
then `pio device monitor -d firmware`, 115200 baud. It takes no commands. Once a second it prints four lines
such as

```text
CH1 00h:C0 R:99.99 ohm fault:00
CH2 00h:00 converter silent or reset
```

- On the desk the inputs are open, so any values are right there: only the lines have to come. Opening the
  monitor usually resets the Nano.
- D1 is blue for a second after a reset, then red while the stop is pressed or its lead is off, else green.
- `R` is one reading, not averaged: 430 Ω × (the 16 bits of registers 01h and 02h, shifted right by one)
  / 32768. So exactly 100 Ω gives 99.99 or 100.01, one step is 0.013 Ω, and full scale is 429.99.
- `fault` is register 07h. The sketch clears it after each line, so it shows the faults of the last second.
- `converter silent or reset` comes when 00h is not `C0`, or the fault thresholds are gone. Then there is no
  resistance, and the sketch sets that converter up again.
- For 50 Hz mains, take the `;` away from `build_flags` in `firmware/platformio.ini`. Step 6 then shows `C1`.
- It switches nothing, and keeps D2, D3 and D4 as inputs with no pull-up. It has not run on a board.

## Results

Write the values here, then make a
[bench record](https://github.com/feastorg/bread-infra/blob/main/spec/slice/bench-records.md) with the
board's stamp, the instruments and the sketch's commit.

| What (step first) | Expected | Read | Date |
| --- | --- | --- | --- |
| 2: 12V, +5V and +3.3V to GND | well above 100 Ω | | |
| 4: supply current | below 20 mA | | |
| 4: +5V / +3.3V | 4.9 to 5.1 V (5.3 V at most) / 3.2 to 3.4 V | | |
| 5: peak on +5V | under 5.5 V | | |
| 7: 100 Ω on channels 1 / 2 / 3 / 4 | 98.5 to 101.5 Ω (1 %) | | |
| 8: RTD+ / RTD− open, on all four | fault `80` or more / with `40` | | |
| 9: D2, released / pressed | above 4 V / below 0.5 V | | |
| 10: ice water / boiling water | 99.4 to 100.6 Ω / 137.7 to 139.3 Ω | | |
| 11: 100 Ω after 30 minutes | within 0.3 Ω of step 7 | | |
| 3 and 6: as written | yes | | |
