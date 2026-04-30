(
var out_path = "OUTPATH".getenv; // Grabs the path from the terminal
var score, pattern;

if(out_path.isNil) { 
    "Error: No output path provided.".error; 
    0.exit; 
};

// 1. Define the same Synth (write to disk for NRT)
SynthDef(\testPulse, { |out, freq = 440, amp = 0.1, dur = 0.5|
    var env = EnvGen.ar(Env.perc(0.01, dur), doneAction: 2);
    var snd = Pulse.ar(freq, 0.5) * env * amp;
    Out.ar(out, Pan2.ar(snd, 0));
}).writeDefFile;

// 2. Create the Score from a Pattern
pattern = Pbind(
    \instrument, \testPulse,
    \dur, 0.2,
    \degree, Pseq([0, 2, 4, 7], 1),
    \amp, 0.2
);
score = pattern.asScore(duration: 2.0);

// 3. Render as 16-bit WAV
score.recordNRT(
    outputFilePath: out_path,
    sampleRate: 44100,
    headerFormat: "WAV",
    sampleFormat: "int16", // This forces compatibility with aplay
    options: ServerOptions.new.numOutputBusChannels_(2),
    action: { "Export Complete. You can now run aplay.".postln; 0.exit; }
);
)