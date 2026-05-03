// duration definition
1::second / 2 => dur beat;

// recorder in the chain
SinOsc osc => Gain g => WvOut w => dac;
if( me.args() > 0 ) me.arg(0) => w.wavFilename; // Record if there is arg 0 for file name

440 => osc.freq;
0.5 => osc.gain;

1::second => now;