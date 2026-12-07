# Savells Bot

An AI robot with an ESP32 for a body and Claude for a brain.

## Hardware

- **Board:** Hosyond 4.0" ESP32-32E display (LCDWiki E32R40T / E32N40T):
  ESP32-WROOM-32E, 4MB flash, no PSRAM, ST7796S 320x480 SPI screen,
  speaker connector, microSD slot, RGB LED.
  [Pinout and docs](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display)
- **Still needed for voice:** an INMP441 I2S microphone, and a small
  8 ohm speaker with a 1.25mm 2-pin plug for the board's speaker socket.

## Design

The ESP32 is the robot's face, ears and mouth. A "brain" program on another
computer does the AI work (speech to text, Claude, text to speech) and talks
to the robot over Wi-Fi.

## Roadmap

1. **Animated face** (done, in `firmware/`): eyes that blink and look around,
   with ten expressions.
2. Wi-Fi link to a brain server; typed chat with Claude drives the face.
3. Voice out: the robot speaks replies through the speaker.
4. Voice in: microphone, so you can talk to it.
5. A body: servos for head movement, a 3D-printed shell.

## Flashing the firmware

Install [PlatformIO](https://platformio.org/install) (the VS Code extension
is the easiest route), plug the board in over USB-C, then:

```bash
cd firmware
pio run -t upload
pio device monitor
```

Change the expression by pressing the BOOT button, tapping the screen, or
typing a name in the serial monitor: `neutral`, `happy`, `sad`, `angry`,
`surprised`, `sleepy`, `curious`, `thinking`, `listening`, `speaking`.

Options in `firmware/platformio.ini`:

- `BOT_ROTATION`: change `1` to `3` if the face is upside down.
- `BOT_USE_TOUCH`: set to `0` if your board has no touch screen.
