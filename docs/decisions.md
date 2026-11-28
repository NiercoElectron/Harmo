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
  chord that was built, with its degree. Since [decision 19](#19-the-progression-in-the-center-and-what-could-come-next)
  the circle is a tool on the side for changing a chord; the progression is the center.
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
- **Status:** adopted, built in [decision 20](#20-time-bars-and-the-loop)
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

## 8. Recording

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** Harmo records in three ways: audio over the progression while it plays (singing or playing a melody,
  like a sketch of a song); chords played on a MIDI keyboard, turned into chords in the progression; and the
  progression's own sound exported to an audio file (WAV or MP3).
- **Why:** I want to sketch whole ideas in Harmo, not only the chords.
- **Notes (from Claude):** recorded audio must be shifted by the delay of the sound card, or it lands out of time. A
  MIDI keyboard works in Chrome and Edge but not in Safari. A project with audio becomes a zip with the JSON and the
  audio inside ([file-format.md](file-format.md)). Claude suggested recording after the first version, since it needs
  the playback, the loop and the bars working first; not decided yet.

## 9. C++ with JUCE

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** Harmo is written in C++ with [JUCE](https://juce.com), the library most audio apps and plugins are
  made with. It runs on its own (standalone) and as a plugin inside a DAW, on computers.
- **Why:** I won't make an app that can't have all the features I want. Claude compared four options: TypeScript with
  React (like Lydia), .NET, C++ with JUCE, and a mix. TypeScript was its recommendation, because I already know it and
  every feature is possible in a browser. But only C++ with JUCE gives the lowest recording delay on every system and
  lets Harmo run inside a DAW, sending its chords straight to the song.
- **What it costs:** C++ is the hardest of the four, the interface takes more work than in React, Harmo no longer opens
  in a browser, and nothing from Lydia's code carries over. Phones are possible with JUCE, with more work.
- **The license:** JUCE is offered under the AGPLv3 or under its own license (free up to US$20,000 of revenue a year),
  as its [license page](https://juce.com/legal/juce-9-licence/) and [FAQ](https://juce.com/get-juce/) say (read on
  2026-11-28). Its own license doesn't fit an open source project, so Harmo built with JUCE is under the AGPLv3; this
  affects decision 7.
- **Before that, with TypeScript in mind:** the MIDI keyboard was limited to Chrome and Edge, and saving depended on the
  browser (decision 8 and the file format). With JUCE both work the same on every system.

## 10. My code under MIT, the app under the AGPLv3

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** the code I write for Harmo stays under the MIT license (decision 7). The app built with JUCE, as it is
  shared, is under the AGPLv3, because that is the license JUCE is used under (decision 9). The README explains it.
- **Why:** Claude gave two options: the whole repository under the AGPLv3, which it recommended as simpler, or this one.
  I chose this one: my own code can still be taken under MIT, for example the music theory, which doesn't use JUCE.

## 11. The interface drawn with JUCE

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** the interface is drawn with JUCE, in C++, not made in HTML and JavaScript inside JUCE (WebView).
- **Why:** Claude's recommendation: one language for everything, and lighter inside a DAW. Lists and menus take more
  work than in a web page.

## 12. Standalone and VST3 on Windows first

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** the first builds are Harmo on its own (standalone) and the VST3 plugin, on Windows. The AU plugin and the
  Mac come later; I have a MacBook to test on.
- **Why:** Windows is where I make music, and VST3 is the format most DAWs on Windows load.
- **Both matter the same:** I'd use both, so neither is the main one. The screen, the circle, the instruments and the
  music theory are the same code in both; on its own, Harmo plays, records and saves `.harmo` files itself, and inside
  a DAW the DAW does those, while Harmo sends its chords to the song.

## 13. How the code is built and tested

- **Date:** 2026-11-28
- **Status:** planned
- **Decision:** as Claude suggested:
  - **VS Code** as the editor, with the **Build Tools for Visual Studio 2022** as the compiler on Windows (the compiler
    alone, without the Visual Studio editor);
  - **CMake** describes what makes the app and the plugin, and how to build them;
  - **JUCE 9 is downloaded by CMake**, at a fixed version, the first time the code is built, like `npm install` does in
    Lydia, instead of being kept in the repository;
  - **Catch2** for the tests;
  - **the music theory in plain C++, without JUCE**, so its tests run in seconds without opening the app, and it can be
    used apart from Harmo under MIT (decision 10).
- **Why:** I use VS Code and not Visual Studio. Downloading JUCE through CMake needs no git commands besides the usual
  ones.
- **How:** [CMakeLists.txt](../CMakeLists.txt) builds three parts: `harmo_theory` (the music theory), `Harmo` (the app
  and the VST3 plugin, JUCE 9.0.6) and `harmo_tests` (Catch2 3.16.1). [CMakePresets.json](../CMakePresets.json) has a
  `theory` preset that builds only the theory and its tests, without JUCE. The first theory names chords and degrees
  from intervals, with the spelling a musician would use (F# and a seventh give E#, not F).
- **Checked (2026-11-28):** on my PC, with the Build Tools 2022 (MSVC 19.44) and CMake 4.4.4, everything builds with no
  warnings, and the 16 tests in `tests/theory/` pass: reading intervals and notes, moving a note by an interval, chord
  names (Dm7, G7sus4, E#dim…) and degrees (ii, bVII, vii°, bVI+). The app opens a window with Harmo's name and "Dm7 is
  the ii of C major", worked out by the theory. FL Studio 2024 (24.2.1) finds the VST3 plugin and verifies it: "ok",
  a 64-bit synth by NiercoElectron.
- **How Harmo shows in a DAW (Claude's choices in the first code, which I accepted on 2026-11-28):** an instrument
  that takes MIDI in and sends MIDI out; the maker's name "NiercoElectron"; the codes `Nrco` and `Hrmo`. The codes
  can't change after the first release, or saved DAW projects lose Harmo.

## 14. The circle of intervals

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** the first part of Harmo is the circle (decision 2), on its own: no sound, no progression and no scale
  yet:
  - **The root is found by Harmo**: it tries the marked notes until one gives the chord a name, and keeps the root it
    had while that still gives a name. A **right click** makes a note the root by hand. The other option was the first
    note clicked.
  - **Each point shows its interval from the tonic and, smaller, its note.** The other option was only the interval.
  - **The shape and the colours by role** (root, third, fifth, seventh, other) come now, not later.
  - **A tonic selector** above the circle now; the scale comes with the progression.
  - **The spelling comes from the chord recognized**: three notes 0, 3 and 6 semitones apart make a diminished chord,
    so the 6 is a b5. With no name, the circle's own spelling: 1, b2, 2, b3, 3, 4, b5, 5, b6, 6, b7, 7.
  - **Ready shapes** (maj7, m7, sus4…) come in the next step (decision 16).
- **Why:** the circle is the heart of the idea, and it can be tried with the eyes before Harmo makes any sound.
- **How:** the music theory reads the circle ([Circle.h](../source/theory/Circle.h)): it recognizes chords by
  semitones (`matchChord`), finds the root, spells the notes and gives each its role. When no root was there before,
  the first one going round from the tonic wins, so C, E, G and A are C6, and B, D, F and A are Dm6, until a right
  click says otherwise. The circle ([CircleComponent.cpp](../source/plugin/CircleComponent.cpp)) is kept in the
  processor, so a DAW can close and open the window without losing it. How notes and intervals are written on it
  changed the same day: decision 15.
- **Checked (2026-11-28):** `tests/theory/CircleTests.cpp` checks the root found (Dm7, G7, Em), the root kept (Am to
  Am7, C to C6), the root moved when it stops giving a name or is unmarked, the root chosen by hand (Am7, Bm7b5, kept
  with no name), the spelling (b5 in Cdim, #5 in Caug, bb7 in a dim7, 9 in Cadd9), the circle's own spelling and each
  note's role. In the app, clicking D, F, A and C shows Dm7, ii in C, and a right click on F turns it into F6, IV in C,
  with the colours of each role. Not tried inside FL Studio yet.

## 15. Interval names without sharps or flats, and note names with sharps

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** I don't like flats much, so:
  - **Intervals are named by their kind and number**, the system taught in Brazil as T, 2m, 2M, 3m, 3M, 4J, 5d, 5J,
    6m, 6M, 7m, 7M. On the screen they are in English for now, R, m2, M2, m3, M3, P4, d5, P5, m6, M6, m7, M7 (and M9,
    A11, m13…), around the circle and inside its marked notes; the Portuguese names come with the translations, like
    Lydia's. It was my idea; Claude had offered to swap only b5 and b6 for #4 and #5.
  - **Note names use sharps** (C#, D#, F#, G#, A#), with a ♯/♭ choice above the circle for flats. The choice is mine
    as a person, not the song's: it is kept on the computer and shared by the app and the plugin.
  - **Degrees keep their flats** (bVII), as degrees are taught.
- **Why:** the interval names say what an interval is without a sign, and C# reads better to me than Db. Inside,
  Harmo still spells as a musician would (b3, #5, E#, the b5 of Db is Abb), in the theory and in the files: only what
  is shown changes.
- **How:** `qualityName` names an interval and `plainNote` writes one of the 12 keys with sharps or flats
  ([Interval.h](../source/theory/Interval.h), [Note.h](../source/theory/Note.h)). The choice is kept in
  `%APPDATA%\Harmo\Preferences.settings` ([Preferences.h](../source/plugin/Preferences.h)), its own file, because
  JUCE's standalone app keeps its audio settings in `Harmo.settings` in the same folder, as Claude found while testing.
- **Checked (2026-11-28):** 34 tests pass. `IntervalTests.cpp` checks every interval name from R to M13 and the
  circle's twelve; `NoteTests.cpp` checks the names with sharps and with flats. In the app, the circle shows R, m2, M2…
  around it, R, m3, P5 and m7 inside Dm7, and C#, D#, F#; pressing ♭ turns them into Db, Eb, Gb, and ♯ back.

## 16. Ready shapes

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** the 21 chords Harmo knows are buttons in a column to the right of the circle, in groups: triads (maj,
  m, dim, aug, sus2, sus4, 5), sixths (6, m6), sevenths (7, maj7, m7, m(maj7), ø7, dim7, 7sus4) and ninths (add9,
  m(add9), 9, maj9, m9).
  - **A shape goes on the chord's root**, or on the tonic when the circle is empty, in place of the notes that were
    there. One click when the root is already right. The other option was to choose the shape and then click its root.
  - **A right click carries the shape** to another note while its button is lit: Dm7, then a right click on F, is
    Fm7. With notes marked by hand, a right click still only makes a note the root (decision 14). A left click that
    changes the notes turns the shape off.
  - **All of them, in groups**, rather than only the ten most used.
  - **The half-diminished chord is written ø7**, not m7b5: no flat (decision 15). Its degree stays vii°, as the
    seventh doesn't show in degrees.
- **Why:** building a chord with one click, and moving it by turning it, is the speed the circle promised.
- **How:** the list of shapes is the same list Harmo names chords with (`chordShapes` in
  [Chord.h](../source/theory/Chord.h)), so a shape and its name can't disagree; `placeShape` in
  [Circle.h](../source/theory/Circle.h) marks its points. The buttons are in
  [ShapesPanel.cpp](../source/plugin/ShapesPanel.cpp); the window is wider (980 points) to make room for them.
- **Checked (2026-11-28):** 38 tests pass. `CircleTests.cpp` checks the four groups in order, the points of a few
  shapes (m7 on D, 9 on G, dim7 on B), ø7, and that every shape on every one of the 12 roots is read back as itself,
  even C6 against Am7, Dm6 against Bø7, and dim7 and aug, which look the same from every note. In the app: m7 on an
  empty circle gives Cm7; a right click on D carries it to Dm7, with m7 lit; ø7 then gives Dø7, ii° in C; a left click
  on G turns the shape off. Claude found that CTest on Windows can't run a test whose name has ø in it (the console
  mangles it), so test names stay in plain ASCII (AGENTS.md).

## 17. Hearing the chord

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** Harmo plays the chord on the circle:
  - **The easiest sound for now**: a soft electric piano made by the code, with no recorded samples. Later, I want
    Harmo to be able to play through other instrument plugins (in the roadmap).
  - **It plays whenever the chord changes** (a note clicked, a ready shape, the tonic), and again with **▶ Play** or the
    space bar.
  - **A bass and the chord**: the root an octave down, between E2 and D#3, and the chord's notes together from middle
    C up to B4, like two hands on a piano.
  - **In a DAW, its own sound and MIDI**: the same notes go out as MIDI, so another instrument can play them; it is
    the start of sending the chords to the song (decision 12).
- **Why:** a chord is for hearing; and the progression will need sound to play in a loop.
- **How:** [Voicing.h](../source/theory/Voicing.h) decides the notes. The window hands them to the audio thread
  through [ChordScheduler.h](../source/audio/ChordScheduler.h), a small ring of requests that neither side ever waits
  on, which switches the notes on at the start of the next block and off two seconds later. The sound is
  [Synth.h](../source/plugin/Synth.h): a sine with a touch of its octave that fades like a struck key, 24 notes at
  once. Notes coming in from a MIDI keyboard are played too. The window keeps the keys, and its buttons don't, so the
  space bar can't press a ready shape again by mistake.
- **Checked (2026-11-28):** 54 tests pass. `VoicingTests.cpp` checks the notes of Dm7, C and G, and that the bass and
  the chord stay in their ranges for every root in every key. `ChordSchedulerTests.cpp` checks that a chord starts at
  the first sample of the next block, stops after its length at the exact sample, is cut by a new chord, and that a
  full ring refuses without breaking. `tests/plugin/SoundTests.cpp` runs the processor as a DAW would: silence before
  anything is asked; Dm7 then sounds, never clipping, sends five notes out as MIDI and lets them go after two seconds,
  silent by three; a note from a MIDI keyboard sounds. I heard it in the app the same day: it works, though the sound
  is a bit ugly. Good enough for now; a better sound can come with the other sounds in the roadmap.

## 18. The progression, the scale and the keys 1 to 7

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** a row of chords above the circle, which edits the chord selected in it:
  - **This step brings the progression, the scale and the keys 1 to 7**; the time signature, the BPM, the length of
    each chord and the loop come in the next one. Until then ▶ Play gives each chord a bar of 4/4 at 90 BPM.
  - **The keys 1 to 7 add a triad, and with Shift its seventh chord**: in C major, 2 is Dm and Shift+2 is Dm7.
  - **The seven modes**: major, Dorian, Phrygian, Lydian, Mixolydian, minor and Locrian. Harmonic and melodic minor
    come later. The scale lights its notes on the circle and decides the chords of 1 to 7; it doesn't change the chords
    already in the progression (changing a whole progression's mode is in the roadmap).
  - **+ adds a copy of the selected chord** just after it, to change it on the circle; with nothing selected, the chord
    on the first degree.
  - **▶ Play and the space bar play the whole progression** from the start, and stop it; the chord sounding is lit.
    Clicking a chord in the row plays only it.
  - **The progression can be empty**; then the circle waits for + or 1 to 7. It was my choice; Claude had suggested
    always keeping one chord.
  - On its own, Claude added **Delete** to remove the selected chord and **the arrows** to walk through the
    progression, and told me so; a chord is moved by dragging it.
- **Why:** a builder of progressions needs the progression; the keys 1 to 7 are the fastest way to the usual chords.
- **How:** the song ([Song.h](../source/model/Song.h), plain C++) keeps the tonic, the scale and the chords, each as
  points on the circle counted from the tonic, so a new tonic moves the whole progression. The chords of each degree
  are stacked thirds inside the scale ([Scale.h](../source/theory/Scale.h)), and a chord added with a key lights its
  ready shape. The progression is played by the same scheduler as a single chord
  ([ChordScheduler.h](../source/audio/ChordScheduler.h)), which now takes up to 64 chords and shares back which one is
  sounding; the window looks 30 times a second to light it. The row is
  [ProgressionStrip.cpp](../source/plugin/ProgressionStrip.cpp); when it holds more chords than fit, they narrow, and
  past that the last ones go out of sight until scrolling comes (in the roadmap).
- **Checked (2026-11-28):** 79 tests pass. `ScaleTests.cpp` checks the triads and seventh chords of the major and minor
  scales (C, Dm, Em, F, G, Am, Bdim; Cm, Ddim, D#, Fm, Gm, G#, A#) and the chord that gives each mode its colour (bII in
  Phrygian, II in Lydian, bVII in Mixolydian, i° in Locrian). `SongTests.cpp` checks adding after the selected chord,
  copying, removing and what gets selected, dragging, the arrows, and a new tonic moving Dm7 G7 Cmaj7 to Am7 D7 Gmaj7.
  `ChordSchedulerTests.cpp` checks chords played one after the other at the right sample, a silent bar for an empty
  chord, stopping, and a click stopping the progression. `SoundTests.cpp` plays two chords as a DAW would and checks the
  second sounds after a bar. `WindowTests.cpp` builds the window without a screen, presses 1, 6, Shift+2, Shift+5, the
  left arrow and Delete, and saves a picture of it: C Am Dm7 G7, with Dm7 on the circle.

## 19. The progression in the center, and what could come next

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** I put aside the idea of the circle as the center of Harmo. **The progression is the center**: it starts
  from a tonic and works in that key, and **each chord has suggestions of what could come next**. The circle becomes a
  tool to change a chord:
  - **The circle on the side**: the progression and its suggestions take the middle of the window; the circle, the key
    to its colours and the ready shapes go to a panel on the right, always there, editing the selected chord.
  - **The suggestions follow the selected chord**: a row of cards under the progression. A click adds a card just
    after the selected chord and plays it, which makes it the new selected chord, with its own suggestions. Suggesting
    only after the last chord was left out. At first the mouse resting on a card played it too; I had it taken out the
    same day, because it confused me, and asked for **a right click to play a card** without adding it. The tooltip
    says so.
  - **A × in the corner of each chord**, shown on the chord under the mouse, removes it, besides Delete. The selected chord stays selected, unless it is the one removed.
  - **Four kinds of suggestions**, all of them: chords of the key, secondary dominants, borrowed chords and tritone
    substitutions.
  - **Each card says its move** under the chord's name: `ii → V`, `V7/ii`, `iv from minor`, `subV7`. Grouping the
    cards under titles, or showing only the chords, were left out.
- **The rules, suggested by Claude** (to change as I use them):
  - **In the key**, up to 4: the chords of the scale the root moves to, the strongest moves first: down a fifth, up a
    fifth, up a step, down a step, down a third. A dominant seventh also tries a half step down, so Db7 goes to C.
    Diminished triads are left out. A chord with a seventh gets seventh chords; a triad gets triads.
  - **Secondary dominants**, up to 3: the V7 of each chord above, when it isn't already in the scale (G7 in C major
    is the key's own V7).
  - **Borrowed chords**, up to 3: in a scale with a major third, from the minor on the same tonic (iv, bVII, bVI,
    bIII, the most used first); in a scale with a minor third, from the major (V, IV). A chord already in the scale
    isn't borrowed, like bVII in Mixolydian.
  - **Tritone substitutions**, up to 2: the dominant seventh a half step above each chord of the key above, the one
    going home first.
- **Why:** what I want to do faster is build progressions, so the progression must be what I look at. The suggestions
  make the next chord a click away, and the name of each move teaches why it works.
- **How:** the rules are plain C++ ([Suggest.h](../source/theory/Suggest.h)), working on points counted from the
  tonic, so they are the same in every key. The cards are [SuggestionsPanel.cpp](../source/plugin/SuggestionsPanel.cpp);
  the mouse resting on a card lights it and shows a sentence on why the move works, without playing it. The chords of
  the progression are bigger, and the window starts at 1100 by 780.
- **Checked (2026-11-28):** 90 tests pass. `SuggestTests.cpp` checks what comes after I, ii7 and V7 in C major (F G Dm
  Am; C7 D7 A7; Fm Bb Ab; Gb7 Ab7 after C, and G7 Am7 Em7 Cmaj7 … Db7 after Dm7), that D7 goes first to G7 and Db7 to
  Cmaj7, the minor key (Fm Gm Bb Ab after Cm, with G and F from major), bVII as a chord of Mixolydian, and that every
  suggestion in every mode is a chord Harmo can name. `SongTests.cpp` checks a suggestion added after the selected
  chord keeps its root (A, C, E, G stays Am7), and that the × removes a chord before, after or at the selected one,
  keeping the right chord selected. `WindowTests.cpp` presses the keys, checks that ii → V is the first
  card after Dm7, chooses subV7 (C#7) and saves a picture of the window.

## 20. Time, bars and the loop

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** the progression has a time signature, a tempo and a length for each chord, and plays in a loop:
  - **Rows of 4 bars**, like a chord chart: each chord is as wide as it lasts, the bar numbers are above, and a row
    that fills up goes on in the next one, so the progression doesn't need to scroll sideways. A single scrolling row,
    or blocks of the same size with the length written in them, were left out.
  - **A chord's length is dragged by its right edge**, a beat at a time, **or changed with [ and ]** on the selected
    chord. The shortest is a beat (half a beat is left for later), the longest 16 beats.
  - **All four extras**: a **Loop** button (on to start with), a **Metronome** button (a click on each beat, louder on
    the first of the bar), a **Count-in** button (a bar of clicks before the progression starts) and **Tap** to set the
    BPM by clicking in time.
  - **In 6/8 the BPM counts the dotted quarter**: two beats to a bar, as musicians count it. Counting the eighth was
    left out.
- **Chosen by Claude, and told to me:**
  - The time signatures are 4/4, 3/4, 2/4 and 6/8, as decision 4 says, and the BPM goes from 30 to 300, 90 to start.
  - A new chord lasts a bar of the time signature; + copies the length too.
  - A new time signature changes the bars, not the chords: each keeps its beats.
  - The controls of time sit in a row over the progression, ▶ Play with them; the tonic, the scale, ♯ and ♭ stay at
    the top.
  - While the progression plays, a change to it (a chord edited, added, made longer, a new tonic) is heard from where
    it is, without starting over; a chord changed while it sounds is heard at once. Clicking a chord then selects it
    without stopping the progression. A right click on a suggestion still plays it alone, which stops the progression.
  - Tap takes the average of the last 5 taps, and a pause of more than 2 seconds starts over.
  - In a DAW, Harmo keeps its own tempo, and its metronome doesn't go out as MIDI. Following the DAW's tempo is an
    open question.
- **Why:** without time, a progression doesn't sound like music (decision 4); the loop lets me change it while I hear
  it.
- **How:** the song keeps the time signature, the BPM, the switches and each chord's beats
  ([Song.h](../source/model/Song.h)). The sound counts in beats ([ChordScheduler.h](../source/audio/ChordScheduler.h)):
  the tempo is read on every block of sound, so a new BPM is heard from the next beat, and the window sends the
  progression again after each change. The click is a short sine that dies away
  ([Metronome.h](../source/audio/Metronome.h)), added to Harmo's sound only. Tap tempo is
  [TapTempo.h](../source/model/TapTempo.h). The rows are drawn by [ProgressionStrip.cpp](../source/plugin/ProgressionStrip.cpp),
  inside a part of the window that scrolls up and down when they don't fit; this replaces the narrowing chords of
  decision 18.
- **Checked (2026-11-28):** 115 tests pass. `ChordSchedulerTests.cpp` checks chords of 1 and 2 beats at the right
  sample, the end without the loop and the start again with it, an empty chord as silence, the metronome's accents in
  3/4 and on each time round, no clicks without it, the count-in before the first chord, a new tempo from the next
  beat, and changes while it plays (a changed chord heard at once, an unchanged one left alone, a shorter progression
  going back to its start). `MetronomeTests.cpp` checks where a click starts, that it ends within 30 ms, goes on into
  the next block and is louder on the first beat. `TapTempoTests.cpp` checks the average, a long pause and the limits.
  `SongTests.cpp` checks the beats of each time signature (2 in 6/8), a new chord a bar long, the start of each chord in
  beats and [ and ] between 1 and 16. `SoundTests.cpp` plays as a DAW would: chords of 4 beats at 120 BPM, the loop,
  the metronome heard but not sent as MIDI, and the count-in. `WindowTests.cpp` presses [ and ] and saves a picture
  with Dm7 and C#7 sharing the third bar.

## 21. The key can change in the middle

- **Date:** 2026-11-28
- **Status:** adopted
- **Decision:** a song can change key in the middle, like "Mel na Boca", in A minor in the verse and A major in the
  chorus:
  - **Key changes are marks**, as in a score: a change starts at a chord and holds until the next one. Parts with names
    (verse, chorus) or a scale on every chord were left out.
  - **The scale and the tonic can both change**: a new mode (A minor to A major) or another key (A major to B major).
    A new tonic for the song still moves everything, the changes too.
  - **The Tonic and Scale selectors show the selected chord's key**; choosing there starts a change at that chord, and
    on the first chord changes the song's key. A mark over the chord names the key, and its × takes the change away.
  - From a change on, the keys 1 to 7, the degrees, the circle and the suggestions follow the new key.
- **Chosen by Claude, and told to me:**
  - Each chord is counted from the tonic of its own key, so a new tonic at a change moves the chords in that key, as
    the song's tonic moves the whole progression. A new scale doesn't change them.
  - A change to the key the chord was already in is taken away.
  - A chord added after another takes its key; + doesn't copy a key change.
  - Removing the chord where a key starts hands the change to the next chord; on the first chord, the change becomes
    the song's key.
  - A chord dragged into another key keeps its notes, counted again from its new tonic.
  - The song's key is marked over the first chord only when there is a change somewhere.
- **Why:** many songs change between minor and major, or modulate. With one key for the whole song, the keys 1 to 7
  gave the wrong chords (Bm7 for Bø7 in A minor) and the degrees and suggestions were read in the wrong key.
- **How:** a chord can carry a key change, its tonic as semitones above the song's tonic and its scale
  ([Song.h](../source/model/Song.h)); the key of each chord is worked out from the last change before it. The circle,
  the progression, the suggestions and the sound read each chord in its own key. The marks are drawn by
  [ProgressionStrip.cpp](../source/plugin/ProgressionStrip.cpp). The file gets an optional `key` on a chord
  ([file-format.md](file-format.md)).
- **Checked (2026-11-28):** 124 tests pass. `SongTests.cpp` checks A minor then A major (Shift+2 is Bø7, then Bm7), a
  new tonic at a change moving only its chords and the song's tonic moving all of them, a change to the same key taken
  away, the ×, a removed chord handing its change on, the first chord's change becoming the song's key, a chord dragged
  into another key keeping its notes, and copies not copying changes. `WindowTests.cpp` builds Am7 Dm7 Bø7 Em7 | F#m7
  C#m7 Bm7 with A major from F#m7, checks that the suggestions after Bm7 are read in A major, and saves a picture.

## Open questions

- **Which instruments first:** guitar and piano, or another one (cavaquinho, bass…)?
- **Guitar shapes:** only the ones found in chord books, or also freer jazz voicings?
- **The bass note:** choosing inversions and slash chords (C/E, G/B), and how to mark the bass on the circle.
- **Getting a progression out of Harmo:** text, MIDI for other music apps, a printed chord chart? (Audio is in
  decision 8.)
- **Recording audio:** one track (a sketch) or several (voice, guitar, percussion)? And in which version?
- **Shortest length of a chord:** a beat for now ([decision 20](#20-time-bars-and-the-loop)); half a beat later?
- **Changing the time signature or the BPM** in the middle of a song.
- **In a DAW:** follow the DAW's tempo and its play button, instead of Harmo's own?
- **The file:** is `.harmo` a good name, and should the file keep a history of versions?
- **Languages:** the interface in English with translations, like Lydia, or another way?
- **Error codes:** `HRM-` and a number, like `LYD-` in Lydia?
