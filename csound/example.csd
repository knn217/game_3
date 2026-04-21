<CsoundSynthesizer>

<CsOptions>
-o output.wav   ; output file
-W              ; WAV format
</CsOptions>

<CsInstruments>
sr = 44100      ; sample rate
ksmps = 32
nchnls = 1      ; mono
0dbfs = 1

instr 1
    aout oscili 0.5, p4   ; amplitude, frequency
    out aout
endin
</CsInstruments>

<CsScore>
i1 0 1 440   ; instr 1, start=0s, duration=1s, freq=440Hz (A4)
i1 1 1 660   ; next note
i1 2 1 880
e
</CsScore>

</CsoundSynthesizer>