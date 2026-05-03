// duration definition
2::second / 2 => dur beat;

// recorder in the chain
SinOsc osc => Gain g => WvOut w => dac;
if( me.args() > 0 ) me.arg(0) => w.wavFilename; // Record if there is arg 0 for file name

// your score
200 => osc.freq;
0.5 => osc.gain;

beat => now;

300 => osc.freq;
beat / 2 => now;

400 => osc.freq;
beat / 2 => now;