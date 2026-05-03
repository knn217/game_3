<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>

<CsInstruments>
#include "./instruments/bass.orc"
</CsInstruments>

<CsScore>
#include "./notes/standard.inc"
; Instr | Start | Lngth | Amp | Cutoff | Freq
i "bass"       0.0     1.5     0.8   800      $A2
i "bass"       0.5     1.5     0.8   800      $C5
i "bass"       1.0     1.5     0.8   800      $D5
i "bass"       1.5     1.5     0.8   800      $E5
i "bass"       2.0     1.5     0.8   800      $G5
e
</CsScore>
</CsoundSynthesizer>