# Using Harmo

What each part of Harmo does, and its shortcuts. Every shortcut is also in the [table at the end](#all-shortcuts).

- [The progression](#the-progression)
- [Time and playing](#time-and-playing)
- [What could come next](#what-could-come-next)
- [The circle of intervals](#the-circle-of-intervals)
- [Hearing the chord](#hearing-the-chord)
- [All shortcuts](#all-shortcuts)

## The progression

The progression is the middle of the window: its chords laid out in bars, four to a row like a chord chart, each with
its name and its degree in the key. Everything else is there to build and change its chords: the suggestions under it, and the circle and the
ready shapes on the right, which change the selected chord.

- **Press 1 to 7** to add the chord on that degree of the scale: in C major, 1 is C, 2 is Dm, 5 is G. **With Shift**,
  its seventh chord: Shift+2 is Dm7, Shift+5 is G7. The new chord goes just after the selected one.
- **+** after the last chord adds a copy of the selected chord just after it, to change it on the circle.
- **Click a chord** to select it and hear it; the circle then edits it. **← and →** select the chord before or after.
- **Drag a chord** to move it; a blue line shows where it will land.
- **The ×** in the corner of the chord under the mouse removes that chord. **Delete** (or Backspace) removes the
  selected chord.
- **Scale**, next to the tonic, lights the scale's notes on the circle and decides the chords of 1 to 7: major,
  Dorian, Phrygian, Lydian, Mixolydian, minor or Locrian. The chords already in the progression stay as they are.
- **Tonic** and **Scale** show the key of the selected chord. With the first chord selected, or an empty progression,
  they are the song's key, and **a new tonic moves the whole progression**: Dm7 G7 Cmaj7 in C become Am7 D7 Gmaj7 in
  G.

An empty progression is fine: the circle waits for + or 1 to 7.

### The key changing in the middle

A song can change scale, from A minor in the verse to A major in the chorus, or move to another key. Select the chord
where the change starts, and choose its **Tonic** or **Scale**: the new key holds from that chord until the next
change.

- **A mark over the chord** names the new key, like **A major**, and the song's key is marked over the first chord.
  The **×** on a mark takes the change away.
- From the change on, **1 to 7**, the degrees, the circle and **what could come next** follow the new key: in A minor
  Shift+2 is Bø7, in A major it is Bm7.
- A new scale doesn't change the chords already there. **A new tonic moves the chords in that key**, as it moves the
  whole progression on the first chord.
- A chord added after a chord takes its key, and a chord dragged into another key keeps its notes. Removing the chord
  where a key starts hands the change to the chord after it.

## Time and playing

Over the progression are the controls of how it plays.

- **▶ Play**, or the **space bar**, plays the progression from the start and lights the chord sounding; press it again
  to stop.
- **Each chord lasts its own number of beats**, a bar to start with. **Drag its right edge** (the mouse shows ↔ there)
  to make it longer or shorter, a beat at a time, or press **[** and **]** for a beat less or more on the selected
  chord. A chord lasts from 1 to 16 beats; one that goes past the end of a row goes on in the next one.
- **Time** is the time signature: 4/4, 3/4, 2/4 or 6/8. In 6/8 the beat is the dotted quarter, two to a bar, as it is
  usually counted. A new time signature changes the bars; the chords keep their beats, and new chords last a bar.
- **BPM** is the tempo, from 30 to 300: type it, click − and +, or drag them up and down. **Tap**: click it in time a
  few times and the BPM follows.
- **Loop**, on to start with, plays the progression again and again until it is stopped.
- **Metronome** clicks on each beat, louder on the first beat of the bar. **Count-in** plays a bar of clicks before the
  progression starts, even with the metronome off.

While it plays, keep building: a chord changed, added, moved or made longer, or a new tonic, is heard from where the
progression is, without starting over. A new BPM is heard from the next beat.

## What could come next

Under the progression, **Next after** shows chords that could follow the selected one, each on a card with the name of
its move under the chord. In C major, after Dm7:

- **In the key**: the chords of the scale, the strongest moves first, like **G7 (ii → V)** or **Cmaj7 (ii → I)**.
- **Secondary dominants**: the V7 of one of those chords, to reach it through its own dominant, like **D7 (V7/V)**.
- **Borrowed chords**: from the scale with the other third on the same tonic, like **Fm7 (iv from minor)** in a major
  key, or **G (V from major)** in a minor one.
- **Tritone substitutions**: the dominant seventh a tritone away from a V7, which goes down a half step, like **Db7
  (subV7)** going to C.

**Rest the mouse on a card** to read why the move works. **Right click it** to hear it without adding it. **Click it** to add it just after the
selected chord and hear it: it becomes the selected chord, with its own suggestions, so a progression can be built click after click. A
triad gets triads, and a chord with a seventh gets seventh chords.

## The circle of intervals

The circle, on the right, changes the chord selected in the progression. Its 12 points are the 12 notes of an octave, counted from the **tonic**, at the top, a
semitone per step going clockwise. Outside each point is its interval from the tonic and, under it, its note.

Intervals are named by their kind and number: **R** is the root, **m** minor, **M** major, **P** perfect, **d**
diminished and **A** augmented. Around the circle they are R, m2, M2, m3, M3, P4, d5, P5, m6, M6, m7, M7.

- **The tonic** is the selected chord's key, chosen with **Tonic** at the top left. In a new key the circle turns to
  it, and the chord follows.
- **♯ or ♭** next to it writes the notes with sharps (C#, D#, F#) or flats (Db, Eb, Gb). Harmo remembers the choice on
  your computer, for every song, in the app and in the plugin. Degrees keep their flats, as they are taught: bVII.
- **Click a note** to mark it, and again to unmark it. Anywhere near the point works, its labels too.
- **Harmo finds the root** and names the chord in the middle, with its degree in the key: D, F, A and C in C are
  **Dm7, ii in C**. While the root still gives the chord a name, it stays where it is as you add notes; when it doesn't,
  Harmo looks for another one, going round from the tonic.
- **Right click a note** to make it the root yourself. C, E, G and A are C6 to Harmo; with a right click on A they are
  Am7. A root chosen this way has a second ring, and Harmo doesn't move it while it is marked.
- **The shape** joins the marked notes. Inside each note is its interval from the chord's root (R, m3, P5, m7 in a
  minor seventh chord), and its colour says what it does in the chord: **root**, **third**, **fifth**, **seventh** or
  **other** (a 2, 4, 6, 9, 11 or 13). The key is under the circle.
- **The intervals follow the chord**: the same point is an A5 in an augmented chord and an m6 elsewhere, and an M9 in
  an add9 chord and an M2 elsewhere.
- Notes Harmo has no name for show **?**. A single note shows its name.

In a DAW, the circle stays as it was when the plugin's window is closed and opened again.

### Ready shapes

The buttons under the circle are every chord Harmo knows, in groups: **Triads**, **Sixths**, **Sevenths** and
**Ninths**. The half-diminished chord is **ø7**.

- **Click a shape** to put it on the circle, on the chord's root, in place of the notes that were there. On an empty
  circle it goes on the tonic. Its button stays lit.
- **Right click a note** while a shape is lit to carry the shape there: Dm7, then a right click on F, is Fm7.
- **Click a note** to change the notes by hand: the shape turns off, and a right click again only makes a note the root.

## Hearing the chord

Harmo plays the chord whenever it changes or is selected: a note clicked, a ready shape, another tonic, a chord added or
clicked in the progression, a suggestion clicked or right clicked; while the progression plays, a change is heard in
it instead. **▶ Play**, or the **space bar**, plays the whole progression. The root sounds an octave down, as a bass,
and the chord's notes together above middle C, with a soft electric piano; the notes die away by themselves.

- **In the app**, the sound goes to the computer's speakers or headphones. **Options**, at the top left, chooses the
  sound card and a MIDI keyboard.
- **In a DAW**, Harmo is an instrument: its sound comes out of its own channel. The same notes also go out as MIDI, to
  play them with another instrument.
- **A MIDI keyboard** plays with Harmo's sound too.

In a DAW, the space bar may start the DAW's own playback instead; **▶ Play** always works. Harmo keeps its own BPM
there, not the DAW's, and its metronome is only heard: it doesn't go out as MIDI.

## All shortcuts

| Action                               | What it does                     |
| ------------------------------------ | -------------------------------- |
| Click a note on the circle           | Marks or unmarks it              |
| Right click a note                   | Makes it the root, marking it    |
| Click a ready shape                  | Puts it on the chord's root      |
| Right click a note, with a shape lit | Carries the shape there          |
| × on a chord                         | Removes that chord               |
| Click a suggestion                   | Adds it after the selected chord |
| Right click a suggestion             | Plays it, without adding it      |
| 1 to 7                               | Adds the chord on that degree    |
| Shift + 1 to 7                       | Adds that degree's seventh chord |
| Delete or Backspace                  | Removes the selected chord       |
| ← →                                  | Select the chord before or after |
| Drag a chord                         | Moves it                         |
| Drag a chord's right edge            | Makes it longer or shorter       |
| [ and ]                              | A beat less or more              |
| Space bar                            | Plays or stops the progression   |
