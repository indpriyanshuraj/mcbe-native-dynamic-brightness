# Support

## I need help using the mod

Start with [Discussions](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions).
Setup questions, "is this normal", and configuration help belong there.

## I found a bug

Open a bug report through the
[issue forms](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/issues/new/choose).
The form asks for the details needed to reproduce it; reports without a game
version and launcher version usually cannot be actioned.

## I want a feature

Open a feature request. Describe the problem you are trying to solve, not only
the control you want. Requests that reveal information the game hides will be
declined.

## I found a security problem

Do not open an issue. See [SECURITY.md](SECURITY.md) for private reporting.

## Prereleases are not supported

A **prerelease** is any release GitHub marks as such, whatever its version number. A
prerelease comes with no support commitment. That means:

- Bugs are fixed at the maintainer's discretion, and a fix may arrive only in the next
  prerelease rather than as a patch to the one you are running.
- No backports. Only the newest prerelease is looked at.
- **No backwards configuration compatibility.** A prerelease does not promise that a
  `config.json` written by an earlier prerelease still means the same thing. Keys may be
  added, renamed or removed, and defaults may change. If a setting looks wrong after an
  update, delete `config.json` and let the module write a fresh one.
- Crash reports are welcome and useful, but a prerelease is not a product and should not
  be relied on in a world you care about.

A release **not** marked as a prerelease is supported: it gets fixes, and the version you
report determines what can be done for you.

## Response times

This is a spare-time project. Issues are triaged when time allows; security
reports are looked at first. A lack of response is not a decision.
