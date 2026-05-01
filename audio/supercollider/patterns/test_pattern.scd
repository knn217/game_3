("../common/define.scd").loadRelative;
(~absPathSynthdefs +/+ "test_synthdef.scd").load;

// 2. Create the Score from a Pattern
Pbind(
    \instrument, \testPulse,
    \dur, 0.2,
    \degree, Pseq([0, 2, 4, 7], 1),
    \amp, 0.2
)