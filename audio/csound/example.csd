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
i 2       0.0     1.5     0.8   800      $A2
i 2       0.5     1.5     0.8   800      $C5
i 2       1.0     1.5     0.8   800      $D5
i 2       1.5     1.5     0.8   800      $E5
i 2       2.0     1.5     0.8   800      $G5
e
</CsScore>
</CsoundSynthesizer>