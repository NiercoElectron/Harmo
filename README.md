# Harmo

**A free, open source app for building chord progressions fast.**

[![License: MIT](https://img.shields.io/github/license/NiercoElectron/Harmo)](LICENSE)

Harmo is being planned: there is no app to use yet. What it will do, and why each part is the way it is, is in
[the decisions](docs/decisions.md); what comes first is in [the roadmap](ROADMAP.md).

## The idea

- **The progression in the middle of the screen**, in a key you choose, laid out in bars, with a length for each chord,
  a time signature and a tempo. It plays in a loop while you change it.
- **What could come next, one click away**: after each chord, Harmo suggests the next ones, from the key, secondary
  dominants, borrowed chords and tritone substitutions, each with the name of its move (ii → V, V7/ii, subV7).
- **Change any chord on a circle of intervals.** Click the notes, or choose a ready shape (maj7, m7, sus4…), and Harmo
  names the chord and its degree. On the circle, each kind of chord is a fixed shape: changing the root is only turning
  it.
- **Every chord shown on an instrument**: where to play it on a guitar neck or a keyboard, with the shapes chosen so
  the hand moves little from one chord to the next.
- **Change the key** and the whole progression follows.
- **Record** over the progression, play chords on a MIDI keyboard, and export its sound.
- **On its own or inside your DAW**, as a plugin that sends its chords straight to the song.
- **Projects saved as `.harmo` files**, opened and saved like documents ([the format](docs/file-format.md)).

## Documents

- [The roadmap](ROADMAP.md): what is planned, roughly in order
- [The decisions](docs/decisions.md): why Harmo is built the way it is, and the questions still open
- [The `.harmo` file](docs/file-format.md): how a project is saved
- [The guide](docs/guide.md): how to use Harmo, once there is something to use
- [Contributing](CONTRIBUTING.md): ideas, bugs and code are welcome
- [The changelog](CHANGELOG.md): what changed in each version

## License

The code in this repository is under the [MIT License](LICENSE). Harmo is built with [JUCE](https://juce.com), which it
uses under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html), so the app as built and shared is under the
AGPLv3: anyone who shares Harmo, changed or not, must share its source code too. Parts of the code that don't use JUCE,
like the music theory, can be taken under MIT on their own
([decision 10](docs/decisions.md#10-my-code-under-mit-the-app-under-the-agplv3)).
