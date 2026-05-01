("../common/define.scd").loadRelative;

// 2. Create the Score from a Pattern
{ |instr|
    Pbind(
        \instrument, instr,
        \dur, 0.2,
        \degree, Pseq([0, 2, 4, 7], 1),
        \amp, 0.2
    )
}