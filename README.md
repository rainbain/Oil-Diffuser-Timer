# Rainbain's Oil Diffuser Timer

Hello, this is the code I use to control my oil diffuser.

This is a monolithic solution to the timer problem. Its set and forget, providing a long life of accurate time keeping for the CHCH32V203 RISC-V microcontroller.

## Features
### VCP Configuration
No desktop software is needed to configure it, nor do you need to rebuild the firmware each time. Just fire up a terminal emulator, connecting to the virtual COM port, and use the built in terminal.

The terminal includes help dialog to help you through setting it up.

### Battery Backed RTC
The device uses the well known DS3231 with battery backup to provide ±2 minutes of accurate time keeping.

It also has a battery backup to keep good time even when power is not supplied.

### Calender Program
The calender lets you have up to 12 customizeable events. Allowing you to configure when the diffuser turns on down to the second.

You can also set specific days and months of operation.

### Neopixel
The **Adafruit QT Py CH32V203** the board is built on includes a single neopixel. The code includes setting animations for it to follow during idle, and during each calender event.

### Easy To Maintain and Build
The project uses no external dependencys other than a RISC-V compiler. The code is bare metal and with no dynamic allocation.

The hope is to create a simple long term simple solution comparable to analog timers.

## Hardware
### MCU
The [Adafruit QT Py CH32V203 MCU](https://www.adafruit.com/product/5996).

It also has a QT connector to make it easy to connect to the RTC and other I2C devices.

### RTC
The [Adafruit DS3231 Precision RTC](https://www.adafruit.com/product/5188).

This also has the QT connectors to make it easy to hook up. **Make sure to supply your own QT cable and battery backup. Adafruit sells these too.**

### Oil Diffuser
Any oil diffuser will likily do.

Most of them have a have 2 buttons and operate the same way. This is what I have designed it to work with.

[Here is the exact one I used.](https://www.amazon.com/dp/B07R2DKCXK)

## Inspiration
I was interested in having my oil diffuser follow a schedule so it could turn on before I wake up and turn on as I go to bed.

But I did not want a mobile app or internet enabled diffuser.

I wanted something that would just work.

So I wrote this!

## Hookup

Hookup is simple.

1. Connect the 5V and GND rail from the oil diffuser to the MCU.
2. The on button goes to A0 (on the board, not the MCU GPIO A0).
3. The led button goes to A1.

The device will pull the lines to GND using an open drain output, this is how must buttons are setup.

## Building
It uses a makefile. You will need a a RISC-V compiler installed.

I had some issues on MSYS2, so if you are using MSYS, you may need to add it to the path:
```
export PATH=/mingw64/bin:$PATH
```

Then make it:
```
make
```

If you are on Windows, I have provided wchtool. So you can use the following to both make and flash it:
```
make flash
```