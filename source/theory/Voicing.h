// Which notes are played for a chord, and how high (decision 17): the root an octave down, as a bass, and the chord's
// notes together just above middle C, as a pianist playing it with two hands would. Notes are MIDI numbers: 60 is
// middle C, and each step is a semitone.

#pragma once

#include "theory/Circle.h"

#include <vector>

namespace harmo
{
// The lowest MIDI note of the bass and of the chord: E2 and middle C.
constexpr int bassLowest = 40;
constexpr int chordLowest = 60;

// The notes to play for what is on the circle, lowest first: the bass, then each marked note in the octave from middle
// C. Nothing when nothing is marked. The tonic is one of the 12 keys, from 0 (C) to 11 (B).
std::vector<int> voiceChord(int tonic, const CircleReading& reading);
} // namespace harmo
