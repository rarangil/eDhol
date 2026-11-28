# eDhol in ChucK and Ableton Live

The two drum microphones feed channels 1 and 2 of your audio interface. ChucK processes each channel separately while the Teensy controls the effects over USB MIDI. Live receives the processed stereo signal for monitoring, effects, and recording.

## Try the sound

Install [ChucK](https://chuck.stanford.edu/release/), then run this from the repository root. The demo plays about four seconds of alternating synthetic drum strikes through the effects, using your default audio output.

```sh
chuck --in:0 --out:2 chuck/eDhol.ck:demo
```

## Connect the drum on macOS

1. Connect both microphones to your audio interface and connect the Teensy by USB. Set the microphone preamp levels on the interface.
2. Install a stereo virtual audio device such as BlackHole 2ch. In Audio MIDI Setup, set the interface and virtual device to the same sample rate. [Ableton’s audio routing guide](https://help.ableton.com/hc/en-us/articles/360010526359-How-to-route-audio-between-applications)
3. Run `chuck --probe`. Note the **audio device IDs** for your interface and BlackHole and the **MIDI input ID** for the Teensy. Audio and MIDI IDs come from separate lists.
4. Start ChucK. The example uses interface ID 1, BlackHole ID 2, and Teensy MIDI input ID 0. Replace these with your IDs. The arguments after the filename are MIDI input ID, control profile, and MIDI channel.

   ```sh
   chuck --adc:1 --dac:2 --in:2 --out:2 --srate:48000 --bufsize:256 chuck/eDhol.ck:0:legacy:1
   ```

5. In Live’s **Settings → Audio**, choose BlackHole as the **Audio Input Device** and your speakers or interface as the **Audio Output Device**. Enable stereo input 1/2 in **Input Config**. Create an audio track, set **Audio From** to **Ext. In → 1/2**, and set **Monitor** to **In**. Arm the track to record; its meter should respond to both microphones.

For a direct test outside Live, select headphones or speakers as ChucK’s output device. Start with the monitoring level low to avoid acoustic feedback from the drum microphones.

## Controls

Use `legacy` for the firmware in this repository. Use `split` only if your Teensy is running a sketch with the individual CC assignments listed in the [firmware wiring table](../README.md#wiring-and-midi).

| Control | CC | Action | Profile |
| --- | --- | --- | --- |
| Accelerometer X | 16 | Sweeps the low-pass cutoff | Both |
| Accelerometer Y | 17 | Changes echo time | Both |
| Accelerometer Z | 18 | Changes echo feedback | Both |
| Shared buttons / button 0 | 20 | Toggles dry bypass on a rising edge | Both |
| Pot 0 | 21 | Sets base cutoff | Split |
| Pot 1 | 22 | Sets base echo time | Split |
| Pot 2 | 23 | Sets echo mix | Split |
| Pot 3 | 24 | Sets output level | Split |
| IR 0 and 1 | 25 and 26 | Lower the cutoff on the corresponding side as the CC value rises | Split |
| Button 1 | 27 | Toggles echo return | Split |
| Button 2 | 28 | Toggles cutoff modulation | Split |
| Button 3 | 29 | Toggles mute | Split |

In legacy mode the four pots and two IR sensors share CC 19, so the patch ignores that CC and uses fixed knob settings. All four legacy buttons share one bypass state. With a ground-switch wiring configuration, the bypass toggles on whichever physical action produces a rising CC value.

## Send automation from Live

To control ChucK with MIDI clips, enable the IAC Driver in **Audio MIDI Setup → MIDI Studio**. In Live, enable **Track** for the IAC output, create a MIDI track, route **MIDI To** to that IAC bus on channel 1, and draw the desired CC envelopes in a clip. Start ChucK with the IAC bus’s MIDI input ID. To pass through a live Teensy performance on that route, enable **Track** for the Teensy input in Live and choose it as the MIDI track’s input with monitoring set to **In**. [Ableton’s IAC setup guide](https://help.ableton.com/hc/en-us/articles/209774225-Setting-up-a-virtual-MIDI-bus) · [MIDI CC in Live](https://help.ableton.com/hc/en-us/articles/360010389480-Using-MIDI-CC-in-Live)
