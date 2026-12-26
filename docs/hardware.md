# Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard or -G; upstream notes that the "-B" version comes in a case that
  doesn't fit, and the "1.75C" is a different board).
- A microSD card (FAT32) for the sprites, farm, album and backups.
- Optional: a 3.7 V LiPo with an MX1.25 plug (check polarity), and a small
  speaker on the MX1.25 speaker connector.
- Optional: an LED and a resistor on the rear header, lit while the GO Plus is
  on ([wiring](pokemon-go-plus.md#optional-led)).
- Optional: the 3D-printed Poké Ball case from upstream
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  with 3 M2×4 mm screws and 4 disc magnets (6×2 mm). See
  [3D-printed case](#3d-printed-case).

## 3D-printed case

The case is upstream's Poké Ball on
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
a remix of [“Pokeball” by yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
The board sits in the red top half with the screen tilted toward you; the
optional battery and speaker go in the white bottom half. The print files and
print settings are on the MakerWorld page. Its firmware steps are for the
original project: for this fork, use the [web installer](install.md#web-installer).

Besides the printed parts (two halves, a hinge ring, the power-button cover, the
button and the 4 alignment pins), you need:

- 3 M2×4 mm screws and a small Phillips screwdriver
- 4 disc magnets, 6×2 mm
- a little glue for the button
- optional: a LiPo of about 42 × 25.5 × 11 mm and a speaker of about
  30.5 × 20.5 × 6.7 mm (the sizes the MakerWorld page gives); a straight USB-C
  cable charges it through the slot in the side, without opening the ball

Putting it together:

1. **Flash and prepare the SD card first**, while the board is easy to reach
   (see [Build and flash](install.md)).
2. **Board:** lay it in the top half with the screen facing out through the
   window and fix it with the 3 M2×4 mm screws. Tighten only until the board
   no longer wobbles. Seat it gently: never bend or pull the screen's flex
   cable, or the panel can die.
3. **Power button** (only on the "external power button" print): fit the
   printed cover over the board's PWR button.
4. **Battery and speaker** (optional): put them in their pockets in the bottom
   half and plug them into the board's BAT and SPK connectors.
5. **Alignment pins:** push the 4 pins into the holes in the rim, the two 8 mm
   ones at the back and the two 6 mm ones at the front.
6. **Magnets:** press the 4 magnets into their recesses. Check that the two
   halves attract before you glue anything.
7. **Hinge:** clip each half onto the hinge ring. The print-in-place ring is the
   easy one; if it doesn't turn freely, print the other ring and push a short
   piece of 1.75 mm filament through it as the hinge pin. The ball now opens
   like a clamshell and the magnets keep it shut.
8. **Button:** push the inner button into the outer one and glue it onto one of
   the halves.
