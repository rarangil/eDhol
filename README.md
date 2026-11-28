# eDhol

eDhol firmware reads the accelerometer, potentiometers, IR sensors, and buttons wired to a Teensy 4.1 on a Seraph board. It sends USB MIDI control changes on channel 1 and exposes a serial feed for checking individual sensors.

## ChucK and Ableton Live

The [ChucK patch and routing guide](chuck/README.md) cover stereo microphone processing, Teensy control, and recording the result in Ableton Live.

## Build and load

1. Install Teensy board support in Arduino IDE. See the [Teensyduino installation guide](https://www.pjrc.com/teensy/teensyduino.html).
2. Open [eDhol.ino](firmware/eDhol/eDhol.ino). Select **Teensy 4.1** under **Tools → Board** and **Serial + MIDI** under **Tools → USB Type**.
3. Click **Verify**, then select your Teensy's port and click **Upload**.
4. Use a MIDI monitor to check the channel and CC values below. Arduino Serial Monitor shows each sensor separately. The sketch runs with the monitor closed.

With Arduino CLI and Teensy board support installed, verify from the repository root:

```sh
arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi firmware/eDhol
```

## Wiring and MIDI

The table follows the supplied `eDhol (1).ino`. Pin names are Arduino pin identifiers. See the [Seraph board guide](https://github.com/Calarts-Creative-Computing/Seraph#01--board-overview--hardware-setup) for the board layout.

| Input | Pin order | CC in pin order | Values |
| --- | --- | --- | --- |
| Accelerometer X/Y/Z | A15, A16, A17 | 16, 17, 18 | Inverted 0–127 |
| Potentiometers 0–3 | A0, A1, A2, A3 | 19 each | Inverted 0–127 |
| IR sensors 0–1 | A4, A5 | 19 each | 0–127 |
| Buttons 0–3 | 0, 1, 2, 3 | 20 each | Raw digital 0 or 1 |

A MIDI receiver sees all six pot and IR inputs as CC 19 and all four buttons as CC 20. Use the serial feed to identify which sensor moved. The accelerometer and IR inputs continue transmitting when their two-sample mean exceeds 10, as in the supplied sketch.

Buttons use `INPUT` and require an external circuit that defines both logic states.

The local `eDhol_updated_sensor_testing` sketch records a second wiring and MIDI configuration. Use this comparison when identifying which wiring is installed on the instrument:

| Input | Sensor-test pin order | Sensor-test CC order |
| --- | --- | --- |
| Potentiometers 0–3 | A7, A6, A3, A2 | 21, 22, 23, 24 |
| IR sensors 0–1 | A9, A8 | 25, 26 |
| Buttons 0–3 | 0, 1, 2, 3 | 20, 27, 28, 29 |

The sensor-test buttons switch to ground with internal pull-ups and report 1 when pressed. Its accelerometer wiring and CCs match the table above.

The alternating driver test on digital pins 28 and 29 is disabled by default. To run it on a bench setup with the intended loads connected, set `kAlternateDriverOutputs` to `true` in the sketch.
