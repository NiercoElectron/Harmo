# Contributing to Harmo

Thank you for wanting to help. Bugs, ideas and code are all welcome.

Using an AI agent to write code? Point it at [AGENTS.md](AGENTS.md): it has the rules it must follow here.

Harmo is being planned, and there is no code yet. Ideas are the most useful help right now.

## Reporting a bug

Open an issue with **Bug** and say:

- what you did, step by step, and what happened instead of what you expected;
- Harmo's version, the system, and whether it ran on its own or inside a DAW (which one, and the plugin format);
- the error's code, if Harmo showed one. [docs/errors.md](docs/errors.md) says what each code means.

A project (`.harmo`) or a screenshot that shows the problem helps a lot. If a chord has the wrong name or degree, say
what it should be.

## Asking for a feature

Open an issue with **Idea**, and say what you want to compose or play, and how you do it in another app or on your
instrument if you know.

## Working on the code

```bash
git clone https://github.com/NiercoElectron/Harmo.git
cd Harmo
```

How to install and run it will be here once there is code.

Before a change:

- **Read why things are as they are**: [docs/decisions.md](docs/decisions.md) has a numbered decision for each part of
  Harmo, with what was chosen and what was left out. A change that goes against one should say so.
- **Open an issue first for a bigger change**, so we can talk about it before you spend time on it.

While making it:

- **Comments say why**, in plain words, for someone who doesn't know the code yet.
- **Music is stored as degrees and intervals**, never as absolute notes.
- **Saved files must keep opening**: a `.harmo` from an older version must still open
  ([docs/file-format.md](docs/file-format.md)).
- **Errors get a code**, listed in [docs/errors.md](docs/errors.md).

Before sending it:

- **Add a test** for what you changed: copy one that checks something close to it.
- **Write it down**: a new feature goes into [CHANGELOG.md](CHANGELOG.md) under Unreleased,
  [the guide](docs/guide.md) and the README's list; a choice that someone might ask about later goes into
  [docs/decisions.md](docs/decisions.md).
- **Commit messages** are one sentence saying what the change does, like `Add the circle of intervals` or
  `Let a chord last half a bar`.

Then open a pull request saying what it changes and why, and how you checked it.

## License

What you send is under the same [MIT License](LICENSE) as the rest of Harmo's code. The app built with JUCE is under
the AGPLv3 (see the README).
