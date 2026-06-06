#pragma once

#define PITCH_C(octave)  ((16.35f) * (1 << (octave)))
#define PITCH_CS(octave) ((17.32f) * (1 << (octave)))
#define PITCH_D(octave)  ((18.35f) * (1 << (octave)))
#define PITCH_DS(octave) ((19.45f) * (1 << (octave)))
#define PITCH_E(octave)  ((20.60f) * (1 << (octave)))
#define PITCH_F(octave)  ((21.83f) * (1 << (octave)))
#define PITCH_FS(octave) ((23.12f) * (1 << (octave)))
#define PITCH_G(octave)  ((24.50f) * (1 << (octave)))
#define PITCH_GS(octave) ((25.96f) * (1 << (octave)))
#define PITCH_A(octave)  ((27.50f) * (1 << (octave)))
#define PITCH_AS(octave) ((29.14f) * (1 << (octave)))
#define PITCH_B(octave)  ((30.87f) * (1 << (octave)))

#define DUR_ENDING 0