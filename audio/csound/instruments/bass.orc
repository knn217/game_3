sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr bass
  iLength = p3
  iAmp    = p4
  iCutoff = p5
  iFreq   = p6

  ; envelope (ratio-based)
  iAtk = iLength * 0.005
  iDec = iLength * 0.1
  iRel = iLength * 0.1

  ; Constants
  iMode = 0

  ; aEnv linsegr 0, iAtk, 1, iDec, 0.6, iRel, 0
  aEnv linsegr 0, iAtk, 1, iDec, 0.2, iRel, 0

  ; oscillator
  aSig vco2 iAmp, iFreq, 2, 0.5

  ; filter
  kFiltEnv linsegr 0, iAtk, 1, iDec, 0
  kCutoff = iCutoff * (0.3 + kFiltEnv * 0.7)
  aFilt moogladder aSig, kCutoff, 0.8

  outs aFilt * aEnv, aFilt * aEnv
endin


