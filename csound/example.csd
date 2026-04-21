<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
  ; Create a simple bell-like envelope (Attack, Decay, Sustain, Release)
  aEnv expsegr 0.001, 0.01, 0.3, 1, 0.001
  
  ; Generate the tone using the frequency passed from the score (p4)
  aSig poscil aEnv, p4
  
  ; Output to both speakers
  outs aSig, aSig
endin
</CsInstruments>
<CsScore>
; Instrument | Start | Duration | Frequency (Hz)
i 1  0.0  1.5  440    ; A4
i 1  0.5  1.5  523.25 ; C5
i 1  1.0  1.5  587.33 ; D5
i 1  1.5  1.5  659.25 ; E5
i 1  2.0  2.5  783.99 ; G5
e
</CsScore>
</CsoundSynthesizer>