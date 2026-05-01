// 1. Define the same Synth (write to disk for NRT)
SynthDef(\testPulse, {
    |out, freq = 440, amp = 0.1, dur = 0.5|
    var env = EnvGen.ar(Env.perc(0.01, dur), doneAction: 2);
    var snd = Pulse.ar(freq, 0.5) * env * amp;
    Out.ar(out, Pan2.ar(snd, 0));
}).writeDefFile;
