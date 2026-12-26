# Agent and automation rules

This file applies to any automated contributor: coding agents, batch updaters,
release scripts, and anyone driving changes through an API rather than an editor.
Read it before touching the repository, together with
[CONTRIBUTING.md](CONTRIBUTING.md).

## Say what you are

Every commit an agent or bot writes carries trailers naming it, as
[AI_POLICY.md](AI_POLICY.md) sets out:

```
Assisted-by: <tool name>
Co-authored-by: <tool name> <account noreply address>
```

`Assisted-by` takes a name only - no address. `Co-authored-by` carries an address because
git requires one, and it is required as well when the tool has a GitHub account of its own,
because that is where GitHub shows the attribution. A change with neither is treated as the
work of whoever signed it.

## Where work goes

Never commit to `main`. `main` only ever receives a merge from `develop`, and that merge
is the release. An agent opens a pull request into `develop`, or pushes to a `feat/...` or
`fix/...` branch cut from it; either way the change reaches `main` only later, through
`develop`.

`develop` does not need to be kept in step with `main` and does not need a tidy history -
squash is fine. What must hold is that `main` never gets ahead of `develop`. A commit that
is on `main` and not on `develop` is a mistake, and a conflict on `main` is what a direct
commit causes.

## What you may change without asking

- Bug fixes inside an existing layer, with a test or a stated reason why none applies.
- New settings that add keys and leave every existing key alone.
- Documentation, changelog entries, issue and pull request templates.
- Dependency bumps in `.github/workflows/`.

## What needs a discussion first

Anything that changes the shape of the project: the layering, the signature or
offset storage, the release and packaging flow, the configuration schema, or how
the mod talks to a launcher. Open a Discussion, get agreement, then write code.

## Hard rules

1. **Never rename a configuration key.** Add a new key and migrate in `loadConfig`.
   A rename silently resets every user's setting.
2. **Never inline a signature or offset in code.** They live in `signatures/*.toml`
   and `offsets/*.toml`. A pattern in a `.cpp` file will be rejected.
3. **Never add a signature without its verification note** — the game version it was
   checked on, and how. `verified_on` is not decoration; it is what a bug report is
   checked against.
4. **A header included in a module is invisible to importers.** Anything under
   `include/dynbright/` lives in the global module fragment, so `import dynbright.x`
   does not bring it in. A plain translation unit must `#include` it, and so must a
   module that uses it. This has cost three builds; treat it as a rule, not a gotcha.
5. **Pure arithmetic lives in a header, not a module.** `include/dynbright/encoding.hpp`
   is the one exception to the modules rule: it is constexpr throughout, and the host
   test includes it directly so the test target needs no module support.
6. **The core does not know about the menu.** `src/core/` must not include any `pl/`
   header or call into the menu layer. `src/host/` owns the lifecycle,
   `src/ui/` owns the menu, and `src/ui/` is compiled only into the `.mcmod` target.
7. **One writer for the patch.** Only the tick calls `Controller::update()`. Every
   other entry point publishes intent. Do not write to game code from the UI thread.
8. **Shared state across threads is atomic or locked, and says which in a comment.**
9. **No new dependency without a reason in the pull request**, and no dependency
   that phones home.
10. **Do not bump the version.** Releases are cut from `main` by the maintainer.
11. **Every user-visible change gets a `CHANGELOG.md` entry** under `Unreleased`.
12. **Sign off and sign every commit.** `Signed-off-by` is required; unsigned
    commits are rejected on `main`.

## Batch updates across mod repositories

Signature refreshes are done in a batch when BedrockTools supports a new game
build. For each mod repository:

1. Read the upstream pattern for each signature the mod declares.
2. Update only the entries whose pattern changed. Leave the rest untouched.
3. Set `versions` and `verified_on` to the build the patterns came from.
4. Run the generator and the host tests before committing.
5. One commit per repository, message naming the game build.

Never sync automatically on a schedule. A pattern that still works can be broken
by a mechanical update, and a change that depends on upstream refactors will not
apply here.

## The documentation site

`website/` builds into `docs/`, which is what Pages serves. Two files there are not pages
and are written by `website/scripts/gen-pages.mjs`:

- `sitemap.xml` - the six pages with `lastmod`, referenced from `robots.txt`.
- `llms.txt` - a short plain-text index for a model reading the site.

Both are written after `vite build`, because vite empties `dist/`; the build script runs
the generator twice for that reason. Do not edit either by hand - change the generator.
`robots.txt` lives in `website/public/` and allows everything.

## Before you finish

- Host tests pass locally or in CI.
- The signature generator accepts the data files.
- `CHANGELOG.md` updated.
- The pull request body states what you ran and what you could not test.
