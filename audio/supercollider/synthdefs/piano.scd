SynthDef(\piano1, ugenGraphFunc:{
    |freq = 261.63, vol = 1, gate = 1|
    var ampls = [3.7, 5.4, 1.2, 1.1, 0.95, 0.6, 0.5, 0.65, 0, 0.1, 0.2];
    var freqs = Array.fill(ampls.size, { |i| freq * (i + 1) });
    var waves = Array.fill(ampls.size, { |i| SinOsc.ar(freqs.at(i),mul: ampls.at(i))});
    var mixedwaves = Mix.ar(waves).range(vol * -1,vol);
    var env = Env.perc(0.09,4,curve: -10);
    var final = mixedwaves * EnvGen.ar(env, gate, doneAction: 2);
    Out.ar(0, [final,final]);
}).writeDefFile;

SynthDef(\piano2, {
    arg
    //Standard values
    out = 0, freq = 440, amp = 0.1, att = 0.001, rel = 1, pan = 0,
    //These range from 0 to 1
    tone = 0.25, hollowness = 0;

    var hammer, snd, delay, tonefreq, env;

    env = Env.perc(att, rel, amp * 4, -1).ar(doneAction: 2);

    // Delay line times: freq, freq - 4 cents, freq + 3 cents. In the original this was done by converting freq to midi.
    delay = (1 / (freq * [2.pow(-0.04/12), 1, 2.pow(0.03/12)]));
    tonefreq = tone.linlin(0, 1, 1000, 5000);

    hammer = Decay2.ar(
        in: Impulse.ar(0.001),
        attackTime: 0.008,
        decayTime: 0.04,
        mul: LFNoise2.ar(freq: amp.linlin(0, 1, tonefreq, 2 * tonefreq), mul: 0.25)
    ); //Try LFNoise1, LFNoise0, or even LFClipNoise above for a slightly grainier sound.

    snd = CombL.ar(hammer, delay, delay, 50 * amp);
    snd = HPF.ar(snd, hollowness.linlin(0, 1, 50, 1000));
    snd = snd * env;
    snd = Limiter.ar(snd);
    Out.ar(out, Pan2.ar(snd, pan));
},
metadata: (
    credit: "based on something posted 2008-06-17 by jeff, based on an old example by james mcc",
    category: \keyboards,
    tags: [\casio, \piano, \pitched]
)
).writeDefFile;
