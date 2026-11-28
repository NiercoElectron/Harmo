# The `.harmo` file

How a Harmo project is saved. This is a proposal ([decision 6](decisions.md#6-project-files-harmo)): it becomes the
format once it is chosen, and from then on every change to it is written here.

A project is a JSON text file with the extension `.harmo`. It keeps the music in an abstract way, with degrees and
intervals, never absolute notes: changing the key of a whole song is changing one field.

## Choices behind it

- **JSON text:** readable by a person, easy to compare in git, and read and written by JUCE's own JSON code. When
  recorded audio is saved with a project ([decision 8](decisions.md#8-recording)), the `.harmo` file becomes a zip with
  this JSON and the audio inside.
- **The same data inside a DAW:** when Harmo runs as a plugin, the DAW saves this same JSON inside its own project, so
  a song saved in the DAW opens with its progression.
- **Intervals, not notes:** the root of a chord is an interval from the tonic, and its notes are intervals from the
  root.
- **Intervals written as text** (`"b3"`, `"#5"`) instead of a number of semitones: it keeps the spelling (`b7` is not
  `#6`) and uses the same names as the circle.
- **Parts and their order from the first version**, even while the app uses only one part, so files saved today open
  without changes once parts arrive.
- **An id on every chord and part**, so the order of parts, the selection and undo can point at them.

## An example

```json
{
  "format": "harmo",
  "version": 1,
  "meta": {
    "title": "My song",
    "created": "2026-11-28T14:00:00Z",
    "modified": "2026-11-28T15:30:00Z",
    "app": "harmo 0.1.0"
  },
  "key": { "tonic": "C", "scale": "major" },
  "time": { "meter": [4, 4], "bpm": 90, "swing": 0 },
  "instruments": [
    { "id": "guitar", "kind": "strings", "name": "Guitar", "tuning": [40, 45, 50, 55, 59, 64], "frets": 19 },
    { "id": "piano", "kind": "keyboard", "name": "Piano", "range": [21, 108] }
  ],
  "sections": [
    {
      "id": "s1",
      "name": "Verse",
      "chords": [
        { "id": "c1", "root": "1", "intervals": ["1", "3", "5", "7"], "beats": 4 },
        { "id": "c2", "root": "6", "intervals": ["1", "b3", "5", "b7"], "beats": 4 },
        {
          "id": "c3",
          "root": "2",
          "intervals": ["1", "b3", "5", "b7"],
          "beats": 4,
          "voicings": { "guitar": { "frets": [null, 5, 7, 5, 6, null] } }
        },
        { "id": "c4", "root": "5", "intervals": ["1", "4", "5", "b7"], "beats": 2 },
        { "id": "c5", "root": "5", "intervals": ["1", "3", "5", "b7"], "beats": 2 }
      ]
    },
    {
      "id": "s2",
      "name": "Chorus",
      "time": { "bpm": 96 },
      "chords": [{ "id": "c6", "root": "4", "intervals": ["1", "3", "5"], "bass": "3", "beats": 4 }]
    }
  ],
  "arrangement": ["s1", "s1", "s2"],
  "view": { "selected": "c3", "instrument": "guitar", "mode": "shape" }
}
```

The verse is Cmaj7 | Am7 | Dm7 (played as x5756x on the guitar) | G7sus4 G7, played twice, and the chorus starts with
F/A at 96 BPM.

## The fields

| Field                      | What it keeps                                                         | Notes                                               |
| -------------------------- | --------------------------------------------------------------------- | --------------------------------------------------- |
| `format`, `version`        | That this is a Harmo file, and the version of the format              | Older versions are converted when opened            |
| `meta`                     | The title, when it was created and changed, and the app that saved it |                                                     |
| `key.tonic`                | The tonic, with its spelling (`C`, `Db`, `F#`)                        |                                                     |
| `key.scale`                | The scale or mode (`major`, `minor`, `dorian`…)                       |                                                     |
| `time`                     | The time signature as `[beats, note value]`, the BPM and the swing    | A part can have its own                             |
| `instruments`              | Each instrument's tuning in MIDI notes, its frets or its range        | One model for every string instrument               |
| `sections[].chords[]`      | The chords of a part, in the order they are played                    |                                                     |
| `key` (optional)           | A new key from this chord on, until the next one: `tonic` and `scale` | Like the song's `key` (decision 21)                 |
| `root`                     | The root of the chord, as an interval from the tonic of its key       | `"2"`, `"b7"`                                       |
| `intervals`                | The notes of the chord, as intervals from its root                    | What the chord is; its name is worked out from them |
| `symbol` (optional)        | A name chosen by hand                                                 | To call a chord C6 instead of Am7/C                 |
| `bass` (optional)          | The bass note, as an interval from the root                           | Inversions and slash chords                         |
| `beats`                    | How long the chord lasts, in beats                                    | Can be a fraction (`0.5`)                           |
| `voicings` (optional)      | A shape chosen on an instrument, by instrument id                     | Without it, Harmo chooses one                       |
| `groove` (optional, later) | How the chord is played: held, strummed, a style                      | On a part or on a chord                             |
| `arrangement`              | The order the parts are played in                                     | A part can come more than once                      |
| `view` (optional)          | What was on the screen when it was saved                              | Can be ignored                                      |

## Opening, saving and closing

1. **A new project** asks for the tonic, the scale, the time signature and the BPM (C major, 4/4 and 90 to start
   with).
2. **Saving**: Ctrl+S writes the file, and Save as chooses another one.
3. **Opening**: choosing a `.harmo` file, or dropping it on the window.
4. **Autosave** to a copy on the computer after every change, so a project closed without saving comes back.
5. **Recent projects** on the start screen, and a warning before closing with changes not saved.

Inside a DAW, the plugin has no Save of its own: the DAW saves Harmo with its project. Opening and saving a `.harmo` file
from the plugin still works, to take a progression from one song to another.

## Files must keep opening

- `version` goes up only when a change can't be read by older code. A file from an older version is converted when
  opened.
- Fields Harmo doesn't know are kept when saving, so a file from a newer version loses nothing.
- A file is checked when opened. If something is wrong, Harmo says so clearly and writes over nothing.
- Exports (text, MIDI, a chord chart) are separate from the project file.
