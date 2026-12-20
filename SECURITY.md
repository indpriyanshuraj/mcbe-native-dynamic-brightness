# Security Policy

This project patches a running game process. A defect here can crash Minecraft
or, in the worst case, corrupt game memory, so reports are taken seriously even
when the impact looks small.

## Supported versions

| Version | Supported |
| --- | --- |
| Latest release | Yes |
| `develop` builds | Best effort, fixes land there first |
| Anything older | No, please update first |

## Reporting a vulnerability

**Do not open a public issue for a security problem.**

Use GitHub's private reporting: go to the
[Security tab](https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/security)
and choose **Report a vulnerability**. That opens a private advisory only the
maintainer can see, and it gives us a place to prepare a fix and a coordinated
release.

If you cannot use that form, contact the maintainer through the address on their
GitHub profile and say that you are reporting a security issue.

## What to include

- Game version and device or emulator, plus the launcher version.
- The mod version from the mod menu or the release you installed.
- Steps that reproduce it, and how reliably.
- Any log output. The mod logs signature and module failures to logcat; please
  include those lines rather than a screenshot of them.
- Whether the problem also happens with the module disabled.

## What counts as a security issue here

- Anything that lets a crafted configuration or a modified data file cause code
  execution, rather than simply being ignored.
- A crash that can be triggered remotely, for example by another player or by a
  server sending crafted packets.
- Signature or offset handling that can be made to patch the wrong address.
- Dependency or build-chain problems, including a compromised upstream package.

Ordinary bugs, wrong colours, settings that do not persist and visual glitches
are normal issues, not security reports. Please use the bug report form for
those.

## What to expect

- An acknowledgement within a few days.
- An assessment of severity and a rough timeline, or a clear reason why it is
  not treated as a security issue.
- Credit in the release notes when a fix ships, unless you ask to stay
  anonymous.
