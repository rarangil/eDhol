// eDhol stereo microphone processor. See chuck/README.md for routing.
class DrumChannel {
    Gain input;
    Gain dry;
    LPF tone;
    Gain filtered;
    DelayL echo;
    Gain feedback;
    Gain echoLevel;
    Gain output;

    fun void setup(int channel) {
        input => dry => output;
        input => tone => filtered => output;
        tone => echo => echoLevel => output;
        echo => feedback => echo;
        output => dac.chan(channel);

        500::ms => echo.max;
        150::ms => echo.delay;
        0.8 => tone.Q;
        0.5 => output.gain;
        0.0 => dry.gain => echoLevel.gain;
        1.0 => filtered.gain;
    }
}

DrumChannel drums[2];
[0.50, 0.50, 0.25] @=> float tilt[];
[0.65, 0.25, 0.22, 0.70] @=> float knobs[];
[0.0, 0.0] @=> float proximity[];
int held[4];
int enabled[4];
1 => enabled[1] => enabled[2];
float mix;
float echoMix;
float master;
150.0 => float delayMs;

fun void applyCC(int cc, int value, string profile) {
    value / 127.0 => float normalized;
    if (cc >= 16 && cc <= 18) {
        normalized => tilt[cc - 16];
    } else if (profile == "split" && cc >= 21 && cc <= 24) {
        normalized => knobs[cc - 21];
    } else if (profile == "split" && (cc == 25 || cc == 26)) {
        normalized => proximity[cc - 25];
    } else {
        -1 => int button;
        if (cc == 20) 0 => button;
        if (profile == "split" && cc >= 27 && cc <= 29) {
            cc - 26 => button;
        }
        if (button >= 0) {
            (value > 0) => int pressed;
            if (pressed && !held[button]) !enabled[button] => enabled[button];
            pressed => held[button];
        }
    }
}

fun void updateEffects() {
    while (true) {
        0.15 * (enabled[0] - mix) +=> mix;
        0.15 * (enabled[1] * knobs[2] - echoMix) +=> echoMix;
        0.15 * ((1 - enabled[3]) * knobs[3] - master) +=> master;
        0.04 * (65.0 + 285.0 * knobs[1] + 50.0 * tilt[1] - delayMs) +=> delayMs;

        for (0 => int i; i < 2; i++) {
            // IR proximity dims each side independently in the split profile.
            250.0 * Math.pow(36.0, knobs[0]) *
                (0.5 + 0.5 * tilt[0]) * (1.0 - 0.75 * proximity[i]) => float cutoff;
            (enabled[2] ? cutoff : 9000.0) => drums[i].tone.freq;
            delayMs::ms => drums[i].echo.delay;
            0.12 + 0.38 * tilt[2] => drums[i].feedback.gain;
            mix => drums[i].dry.gain;
            1.0 - mix => drums[i].filtered.gain;
            (1.0 - mix) * echoMix => drums[i].echoLevel.gain;
            master * 0.65 => drums[i].output.gain;
        }
        5::ms => now;
    }
}

fun void demo() {
    // Alternating synthetic strikes exercise the same DSP path as the mics.
    SinOsc body[2];
    Noise attack[2];
    LPF attackTone[2];
    Envelope decay[2];
    Envelope transient[2];
    for (0 => int i; i < 2; i++) {
        body[i] => decay[i] => drums[i].input;
        attack[i] => attackTone[i] => transient[i] => drums[i].input;
        (105 + 110 * i) => body[i].freq;
        0.25 => body[i].gain;
        0.22 => attack[i].gain;
        2600 => attackTone[i].freq;
    }
    applyCC(21, 105, "split");
    applyCC(23, 62, "split");
    for (0 => int hit; hit < 16; hit++) {
        hit % 2 => int side;
        if (hit == 8) {
            applyCC(25, 95, "split");
            applyCC(22, 81, "split");
        }
        3::ms => decay[side].duration => transient[side].duration;
        decay[side].keyOn();
        transient[side].keyOn();
        5::ms => now;
        135::ms => decay[side].duration;
        26::ms => transient[side].duration;
        decay[side].keyOff();
        transient[side].keyOff();
        215::ms => now;
    }
    800::ms => now;
}

if (dac.channels() < 2) {
    <<< "eDhol requires two output audio channels." >>>;
    me.exit();
}

for (0 => int i; i < 2; i++) drums[i].setup(i);
spork ~ updateEffects();

if (me.args() == 1 && me.arg(0) == "demo") {
    demo();
} else {
    if (me.args() > 3) {
        <<< "Usage: eDhol.ck:<MIDI port>:<legacy|split>:<channel 1-16>" >>>;
        me.exit();
    }
    0 => int port;
    "legacy" => string profile;
    1 => int channel;
    if (me.args() > 0) Std.atoi(me.arg(0)) => port;
    if (me.args() > 1) me.arg(1) => profile;
    if (me.args() > 2) Std.atoi(me.arg(2)) => channel;
    if (channel < 1 || channel > 16 || (profile != "legacy" && profile != "split")
        || port < 0 || (me.args() > 0 && Std.itoa(port) != me.arg(0))) {
        <<< "Usage: eDhol.ck:<MIDI port>:<legacy|split>:<channel 1-16>" >>>;
        me.exit();
    }
    if (adc.channels() < 2) {
        <<< "eDhol requires two input audio channels." >>>;
        me.exit();
    }
    MidiIn midi;
    MidiMsg message;
    if (!midi.open(port)) {
        <<< "Could not open MIDI port", port, "| Run chuck --probe." >>>;
        me.exit();
    }
    for (0 => int i; i < 2; i++) adc.chan(i) => drums[i].input;
    <<< "eDhol ready | MIDI port:", port, "| profile:", profile, "| channel:", channel >>>;
    while (true) {
        // Drain queued messages before waiting, including MIDI sent during setup.
        while (midi.recv(message)) {
            if (message.data1 == 0xB0 + channel - 1) {
                applyCC(message.data2, message.data3, profile);
            }
        }
        midi => now;
    }
}
