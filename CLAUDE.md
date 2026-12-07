# Savells Bot: project notes

An AI robot: an ESP32 body (face, microphone, speaker, later servos) with
the AI work (speech to text, Claude, text to speech) on a brain server that
the robot reaches over Wi-Fi.

## Decisions so far

- Microcontroller route (ESP32), not a Raspberry Pi; the brain runs on a
  server. Where the server lives (PC or cloud host) is still undecided.
- `firmware/` holds milestone 1, an animated face written for the Hosyond
  4.0" ESP32-32E display (ST7796S, 320x480). It compiles but has never run
  on hardware, and that board is in use by another project.
- Hardware is not settled. The owner has two ESP32 devices plugged into
  their computer over USB: one audio device (speaker and microphone) and
  one with a small display and a camera. Their exact models are unknown.

## Next steps

1. Identify the two plugged-in boards (chip, flash size, model) over USB.
2. Decide whether they cover face, audio and vision between them; each
   board can connect to the brain server over Wi-Fi independently.
3. Port the face firmware to the display board and bring up audio on the
   other, then build the brain server.

## Building

`cd firmware && pio run` (PlatformIO). Upload with `pio run -t upload`.
