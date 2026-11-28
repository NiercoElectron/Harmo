# Errors

When something goes wrong, Harmo's message will start with a code, so that it can be looked up here or given in a
report. The messages are in English, so that they read the same for everyone. The prefix of the codes isn't decided
yet (see the open questions in [decisions.md](decisions.md)).

The first digit says where an error comes from. A code is never given to another error, even once its own is no longer
used.

## 0: inside Harmo

None yet.

## 1: projects

None yet. Opening a `.harmo` file that isn't one, that is damaged or that comes from a newer version will each have a
code here.
