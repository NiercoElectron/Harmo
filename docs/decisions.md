# Decisions

Why Harmo is built the way it is: each decision, when it was made, why, and what was checked. The newest decisions are
at the bottom, and the questions not decided yet are at the end.

Each entry has a status: **adopted** (in use), **planned** (decided, not built yet), **replaced** (no longer in use, kept
for the history) or **open** (not decided yet).

This is my log, written in my voice: "I" is me, Enrico. I lead Harmo, and Claude Code, an AI coding assistant, writes
most of the code. Where an idea or a suggestion came from Claude, the entry says so.

## 1. A chord progression builder

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** Harmo is an app for building chord progressions faster than writing chord charts by hand or finding
  them by trial on an instrument. The progression is the center of the screen; everything else is there to build and
  change its chords.
- **Why:** that is what I want to do faster when I compose.

## 2. Chords built on a circle of intervals

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** a tonic is chosen, and a chromatic circle of the 12 intervals from it (1, b2, 2, b3, 3, 4, #4, 5, b6, 6,
  b7, 7) is where each chord is built: clicking the notes, or choosing a ready shape (maj7, m7, sus4…). Harmo names the
  chord that was built, with its degree.
- **Why:** it was my idea. Claude pointed out what makes it fast: on the circle each kind of chord is a fixed shape (a
  major triad is always the same triangle), so changing the root is only turning the shape.
- **Ideas around it (from Claude, not decided):** the degrees from the tonic on an outer ring while each note shows its
  role in the chord (1, b3, 5, b7); the notes of the scale lit and the others dimmed; one color per role (root, third,
  fifth, seventh), the same on the circle and on the instruments; later, a circle of fifths and the notes moving from
  one chord to the next.

## 3. Chords shown on instruments

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** the chord being edited is also shown on an instrument: where to play it on a guitar neck or a keyboard.
  The circle shows which notes; the instrument shows where to play them.
- **Why:** it was my idea: a progression is only useful once it can be played.
- **How (from Claude, not decided):** two views, **Shape** (one playable shape, with arrows to go through the others)
  and **Map** (every note of the chord on the whole neck or keyboard). Every string instrument is one model, a list of
  tunings and a number of frets, so the guitar, bass, cavaquinho, ukulele and others share the same code. Shapes are
  chosen for the whole progression, so the hand moves little, and clicking frets or keys can build a chord too.

## 4. Time from the first version

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** time is part of the first version: a time signature (4/4, 3/4, 2/4, 6/8), BPM with a metronome, a
  length in beats for each chord, and the progression laid out in bars. A chord can last half a bar or several. Ways of
  playing the chords (strumming patterns, styles like bossa nova or baião) come later.
- **Why:** I asked for it: without time, a progression doesn't sound like music.

## 5. The same rules and documents as Lydia

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** the repository follows the way I work on Lydia: rules for AI agents in [AGENTS.md](../AGENTS.md), a
  contributing guide, a changelog, a public roadmap, this log of decisions, a user guide, a list of error codes, and
  issue and pull request templates. Everything in the repository is in English. I make every commit, push, tag and
  merge.
- **Why:** it worked on Lydia, and it keeps every choice written down.

## 6. Project files: `.harmo`

- **Date:** 2026-11-28
- **Status:** open
- **Decision (Claude's proposal, waiting for my choice):** a project is saved as a JSON text file with the extension
  `.harmo`. It keeps the music in an abstract way: the root of each chord as an interval from the tonic, and its notes
  as intervals from the root, never absolute notes. It also keeps the parts (verse, chorus…) and their order from the
  first version, and the shapes chosen on an instrument. The whole format is in [file-format.md](file-format.md).
- **Why:** I asked for a file that opens and closes projects. Storing intervals makes changing the key a single field,
  keeps the spelling of notes (b7 is not #6), and uses the same names as the circle.

## 7. Open source under the MIT license

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** Harmo is open source under the MIT license, the same as Lydia.
- **Why:** anyone can use, change and share the code, and what people send stays under the same license.

## Open questions

- **Technology:** a web app first, so it opens anywhere, as Claude suggested? With the same tools as Lydia (React,
  TypeScript, Vite)?
- **Computer or phone first?** With the circle and the instrument side by side, a phone screen is tight.
- **Which instruments first:** guitar and piano, or another one (cavaquinho, bass…)?
- **Guitar shapes:** only the ones found in chord books, or also freer jazz voicings?
- **The bass note:** choosing inversions and slash chords (C/E, G/B), and how to mark the bass on the circle.
- **Getting a progression out of Harmo:** text, MIDI for other music apps, a printed chord chart?
- **Shortest length of a chord:** is half a beat enough?
- **Changing the time signature or the BPM** in the middle of a song.
- **The file:** is `.harmo` a good name, and should the file keep a history of versions?
- **Languages:** the interface in English with translations, like Lydia, or another way?
- **Error codes:** `HRM-` and a number, like `LYD-` in Lydia?
