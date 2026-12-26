# Contributing

Thanks for taking the time to help. This document covers how work is organised
here, which is deliberately close to
[BedrockTools](https://github.com/QYCottage/BedrockTools) so changes can move
between the two.

## Branch model

| Branch | Purpose |
| --- | --- |
| `main` | Released code only. Every commit here is a version. |
| `develop` | Integration branch. Ongoing work lands here first. |
| `feat/...`, `fix/...`, `chore/...` | One topic per branch, cut from `develop`. |

Open pull requests against `develop`. Releases merge `develop` into `main` and
are tagged from there.

**Nothing is committed to `main` directly** - not by a person, not by a bot, not by a
release script. `main` only ever receives `develop`, as a merge. The order is:

```
feat/... or fix/...  ->  develop  ->  main
```

- Work on a topic branch, open a pull request into `develop`, and let it merge there.
  Squash or a plain merge both are fine; `develop` is a landing place, not a history to
  preserve.
- `develop` does not need to be kept in step with `main`. It may sit ahead, or in the
  middle of a change. What matters is that `main` never gets ahead of it: a change that is
  on `main` and not on `develop` is a mistake.
- Because nothing lands on `main` except a merge from `develop`, `main` cannot conflict.
  If it ever does, a direct commit is what caused it.
- A release is the merge of `develop` into `main` plus a tag.

## Commits

- One topic per commit. If the subject line needs an "and", it is probably two
  commits.
- Prefix the subject with `feat:`, `fix:`, `chore:`, `docs:` or `refactor:`.
- Sign off every commit with `git commit -s`. Contributions without a
  `Signed-off-by` trailer are not merged.
- Sign your commits. Verified signatures are required on `main`.
- If a tool helped write the change, add `Assisted-by: <tool name>` as a trailer - a name
  only, no address - and `Co-authored-by:` for it as well when the tool has a GitHub
  account, since git requires an address there. See [AI_POLICY.md](AI_POLICY.md).
- Describe the change in the body: what was wrong, what you changed, and what
  you tested. Reviews are easier when the reasoning travels with the diff.

## Pull requests

- Fill in the template. The testing section is not optional; state what you ran
  and on which game version.
- Keep a pull request to one concern. A rename bundled with a bug fix will be
  asked to split.
- Say what you could not test. That is more useful than an implied guarantee.
- Link the issue it closes.

## Code expectations

- C++23 with C++ modules, matching the surrounding style. Comments explain *why*, in one or two
  lines; the code explains *what*.
- No new signature or offset without a note on how it was derived and on which
  game version it was verified.
- Shared state touched from more than one thread must be atomic or lock
  protected. Say which, in a comment.
- Configuration keys are permanent once released: renaming one resets every
  user's setting. Add keys, never rename them.
- Accessibility is part of the definition of done. See
  [ACCESSIBILITY.md](ACCESSIBILITY.md).

## Architecture changes

Anything that changes the shape of the project — the layering, the way signatures
and offsets are stored, the release or packaging flow, the configuration schema, or
how the mod talks to a launcher — starts as a
[Discussion](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions),
not a pull request.

The reason is practical: those changes are hard to review as a diff, easy to get
wrong once, and expensive to undo after a release. A discussion settles the shape
first, then the pull request is small and obvious.

Bug fixes, new settings and behaviour inside the existing layers do not need a
discussion. When in doubt, ask in Discussions before writing code.

## Signatures and game updates

Signatures and offsets live as data under `signatures/` and `offsets/`, one file per
entry, each recording the game version it was verified on.

They are updated **in a batch by the maintainer** when BedrockTools publishes support
for a new game build, and never by an automated sync. An automated pull of upstream
data can silently change a pattern that still works, or carry a change that depends on
refactors this project does not have; a batch update is reviewed once, with the game
build in hand.

If a game update breaks something, open an issue with the game version and the
resolution report from the log.

## What will be declined

- Anything that reveals information the game hides: invisible entities,
  entities through walls, other players' data the game does not show.
- Telemetry, analytics or network calls the user did not ask for.
- Bundling game assets.

## Reporting bugs and asking questions

Bugs and feature requests go through the issue forms. Open-ended questions and
show-and-tell belong in
[Discussions](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions).
Security problems do **not** go in either: see [SECURITY.md](SECURITY.md).
