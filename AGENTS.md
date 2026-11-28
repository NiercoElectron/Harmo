# Instructions for AI agents

You are working on **Harmo**, an open source app for building chord progressions, written in C++ with JUCE, that runs
on its own and as a plugin inside a DAW. Read this whole file before changing anything. People contributing by hand
should read [CONTRIBUTING.md](CONTRIBUTING.md) instead; these rules include it and add what an agent needs.

Harmo is at its start: the progression with its time, what could come next, the circle and the sound work; the
instruments and projects are not built yet. The language
([decision 9](docs/decisions.md#9-c-with-juce)) and how the code is built and tested
([decision 13](docs/decisions.md#13-how-the-code-is-built-and-tested)) are chosen. The rules marked **(once decided)**
are filled in when they are.

## Who decides

The maintainer, Enrico, decides what Harmo does. You write code and explain it; you don't choose the scope.

- **Before a new feature, offer options and let the person choose.** List the real choices (behavior, shortcuts, what
  is left out), recommend one, and wait. Don't build your own idea of the feature.
- **Before changing code, say what you will change and why**, in a few plain sentences.
- **Never invent a decision.** If something isn't decided and isn't obvious, ask. Look in
  [docs/decisions.md](docs/decisions.md) first: most questions are answered there.
- **Explain for a beginner.** The maintainer is a student. Say why, not only what, without jargon where a plain word
  works. Music theory terms are fine; programming jargon needs a plain word.
- **Reply in the language the person writes in.** Everything in the repository stays in English (see Language).

## Git

The person you are working for makes every commit, push, tag, merge and branch. **Do not run them.** When a change is
ready, check `git status` and `git log`, then give the commands for Git Bash, with messages in single quotes:

```bash
git add -A
git commit -m 'Add the circle of intervals'
git push
```

- A commit message is one sentence saying what the change does, in the imperative, like
  `Let a chord last half a bar`, not `Fixed bug`.
- **No `Co-Authored-By` lines or other attribution in commit messages**, even if your tool adds them by default.

## Before you write code

1. Read the decisions about the part you will touch: [docs/decisions.md](docs/decisions.md) has one numbered decision
   per feature, with what was chosen, what was left out and how it was checked. Search it for the feature's name.
2. Read the code around it. Follow the patterns already there; don't bring new libraries without asking.
3. Find the test of that part and read it.

## Code rules

- **Comments say why**, in plain English sentences, for someone new to the code. Each module starts with a comment saying
  what it is for. Keep comments true when the code changes.
- **Music is stored as degrees and intervals, never as absolute notes**: the root of a chord is an interval from the
  tonic and its notes are intervals from the root. Notes are worked out only to show and play them.
- **Saved files must keep opening.** A `.harmo` file from an older version must still open: new fields are optional when
  read, with a default for files that don't have them, and fields Harmo doesn't know are kept when saving. Every change
  to the format goes into [docs/file-format.md](docs/file-format.md).
- **Errors** get a code and an English message, listed in [docs/errors.md](docs/errors.md). Take the next free number in
  the right hundred. **Never reuse or renumber a code**, and never translate error messages.
- **No Python** anywhere, including helper scripts. Use Node or CMake.
- **The music theory never includes JUCE.** It is plain C++ (the standard library only), so its tests run without the
  app and it can be used on its own under MIT ([decision 10](docs/decisions.md#10-my-code-under-mit-the-app-under-the-agplv3)).
  Dependencies go one way: the interface and the plugin use the theory, never the other way around.
- **The app and the plugin are the same code** ([decision 12](docs/decisions.md#12-standalone-and-vst3-on-windows-first)):
  a feature works in both, or says why it doesn't.
- **Nothing that can wait runs on the audio thread**: no memory allocation, no locks, no files, no logging inside the
  code that makes sound. A glitch there is heard as a click.
- **Libraries come through CMake** at a fixed version (JUCE 9, Catch2). Don't add one without asking.
- **Folders:** `source/theory/` is the music theory (no JUCE); `source/model/` is the song being built, its tonic,
  scale, time and progression, and tap tempo (no JUCE); `source/audio/` is plain C++ used by the sound (no JUCE); `source/plugin/` is what JUCE runs, the same for the app and the plugin; `tests/` has a folder for each. [CMakeLists.txt](CMakeLists.txt) says what builds what.
- **(once decided)** the style settings. Until then, follow the code around: four spaces, braces on their own line.

## Language

- Everything in the repository is English: code, comments, docs, tests, commit messages.
- Text on the screen is English too, until a decision about translations says otherwise.

## Tests

- **Every change gets a test**, in the repository, never in a temporary folder. Extend the test of that feature, or copy
  the closest one for a new feature.
- **The music must be right**: a chord's name, its degree, a transposition, a shape on an instrument. Check them against
  what a musician would write, not only that the code runs.
- **Report results as they are.** If something failed, say what and show the output. Never call a change done or tested
  when it wasn't.
- Tests are written with **Catch2** in `tests/`, and run with CTest. The music theory (`tests/theory/`) and what is
  plain C++ around the sound (`tests/audio/`) are tested on their own, without JUCE: the `theory` preset builds and
  tests them in seconds, without downloading JUCE. `tests/plugin/` runs the processor with JUCE, as a DAW would, to
  check what it plays and sends as MIDI; it needs the `default` preset.
- **Tests never make sound on the speakers** and don't click in the app on the maintainer's screen while it plays: open
  the app to look at it, and leave the clicking that plays sound to him. To see the window after keys or clicks,
  `tests/plugin/WindowTests.cpp` builds it without a sound card and saves a picture in
  `build/harmo_sound_tests_artefacts/test-output/window.png`.

Before saying a change is done, build everything and run the tests:

```bash
cmake --preset default
cmake --build --preset debug
ctest --preset debug
```

For a change to the music theory alone, the quick way is:

```bash
cmake --preset theory
cmake --build --preset theory
ctest --preset theory
```

The app is at `build/Harmo_artefacts/Debug/Standalone/Harmo.exe`, and the plugin at
`build/Harmo_artefacts/Debug/VST3/Harmo.vst3`. Open the app and look at what you changed: a passing test can still
draw something wrong.

## Documentation, with every feature

A feature isn't finished until these are updated:

- **[CHANGELOG.md](CHANGELOG.md)**, under `## [Unreleased]`, in Added, Changed or Fixed, written for people who make
  music.
- **[docs/guide.md](docs/guide.md)**: how to use it, and the shortcuts table if it has a key.
- **[README.md](README.md)**: the features list, if it is a new feature.
- **[ROADMAP.md](ROADMAP.md)**: take the feature out once it is done, and add what was left for later.
- **[docs/decisions.md](docs/decisions.md)**: a new numbered decision (or an addition to the one it belongs to), with
  Date, Status, Decision, Why, and How and Checked once it is built. It is written in the **maintainer's first person**
  ("my choice", "I chose"), and only says he chose what he really chose; credit the agent where it is true ("Claude
  suggested…"). The Checked part says which test checks what.
- **[docs/file-format.md](docs/file-format.md)**, if the saved file changes.
- **[docs/errors.md](docs/errors.md)**, if there is a new error.

## Environment traps

- **Never kill all Node processes**: the maintainer's own editor runs on them. Stop only what you started.
- **The maintainer uses VS Code, not Visual Studio.** Give steps for VS Code and the terminal, never for the Visual
  Studio editor.
- **The first build downloads JUCE** and takes several minutes; later ones are much faster. It needs the internet the
  first time.
- **A DAW keeps the plugin file open** while it runs: close it before building the VST3 again, or the build fails to
  write it. The same goes for the app: a `Harmo.exe` left open makes the build fail with LNK1168. Ask the maintainer to
  close it; never close his programs yourself.
- **Test names in plain ASCII.** CTest on Windows passes a test's name through the console, which mangles letters like
  ø or °, and then the test is "not found" and counted as failed. Those letters are fine inside the tests.

## Versions and releases

Only when the maintainer asks. How version numbers go up isn't decided yet.
