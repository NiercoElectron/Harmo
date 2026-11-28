# Changelog

Every version of Harmo and what changed in it, newest first. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- **The key can change in the middle**: select a chord and choose its tonic or scale, and the new key holds from there
  until the next change, like A minor in the verse and A major in the chorus. A mark over the chord names it, and its
  × takes it away. The keys 1 to 7, the degrees, the circle and the suggestions follow the key of each chord.
- **Time**: the progression laid out in bars, four to a row like a chord chart, each chord as long as it lasts. Drag a
  chord's right edge, or press **[** and **]**, to change its length a beat at a time. A time signature (4/4, 3/4, 2/4,
  6/8), the BPM with **Tap** to set it in time, a **Loop** to hear it while you change it, a **Metronome** and a
  **Count-in**.
- **What could come next**: under the progression, cards with the chords that could follow the selected one, each with
  the name of its move: chords of the key (**ii → V**), secondary dominants (**V7/ii**), borrowed chords (**iv from
  minor**) and tritone substitutions (**subV7**). The mouse on a card says why the move works; a click adds
  it after the selected chord and plays it, and a right click only plays it.
- **A × on each chord** to remove it, shown on the chord under the mouse.
- **The progression in the middle of the window**, with bigger chords; the circle and the ready shapes are on the
  right, to change the selected chord.
- **The progression**: a row of chords, with the circle editing the one selected. **1 to 7** add the chords of
  the scale (with Shift, their seventh chords), **+** copies the selected chord, chords are dragged to move them and
  **Delete** removes them. **▶ Play** or the space bar plays it, a bar per chord, lighting the chord sounding. A new
  tonic moves the whole progression.
- **Scales**: major, Dorian, Phrygian, Lydian, Mixolydian, minor and Locrian, with their notes lit on the circle.
- **The circle of intervals**: choose a tonic, and click the notes of a chord on a circle of its 12 intervals. Harmo
  finds the root and names the chord with its degree, like **Dm7, ii in C**. The notes are joined into a shape, coloured
  by what each one does in the chord: root, third, fifth, seventh or other. A right click makes a note the root, so C,
  E, G and A can be C6 or Am7. Works in the app and in the plugin.
- **Ready shapes**: the 21 chords Harmo knows as buttons next to the circle, from triads to ninths. A click puts the
  chord on the root; a right click on another note carries it there, so Dm7 becomes Fm7 in two clicks. The
  half-diminished chord is written ø7.
- **Hear the chord**: Harmo plays it whenever it changes, with a bass under it and a soft electric piano sound, and
  again with **▶ Play** or the space bar. In a DAW the notes also go out as MIDI, and a MIDI keyboard plays with
  Harmo's sound.
- **Intervals named by their kind**, R, m2, M2, m3, M3, P4, d5, P5…, with no sharps or flats.
- **Notes with sharps or flats, as you like**: ♯ and ♭ next to the tonic. Sharps to start with; Harmo remembers the
  choice for every song.
