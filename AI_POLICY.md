# AI policy

This project uses AI tools, and says so. The rules here apply to everyone: a person
writing by hand, an agent opening a pull request, and a bot that only bumps a version.

Read this with [AGENTS.md](AGENTS.md), which covers what an automated contributor may
change, and [CONTRIBUTING.md](CONTRIBUTING.md), which covers commits and pull requests.

## Disclosure is required

If a tool wrote any part of a change, say which tool in a trailer:

```
Assisted-by: <tool name>
```

A name is enough: `Assisted-by: Some Agent`, not an address. Use one trailer per tool
that contributed. A commit written by hand needs none; a commit
written by a person with a model's help needs one; a commit written by an agent needs one
naming the agent.

For an AI assistant backed by a GitHub App account, also add that account as a co-author,
so the contribution is attributed where GitHub shows it. Git requires an address on a
`Co-authored-by:` line, so this one carries the account's noreply address:

```
Co-authored-by: <tool name> <account noreply address>
```

`Co-authored-by` is required when the tool has a GitHub account of its own. `Assisted-by`
is required either way. A change with neither is treated as written by the person who
signed it, and they are answerable for it.

## What this means in practice

- The person who signs a commit is responsible for it, whatever produced the diff. "The
  model wrote it" is not an answer to a review question.
- A tool must not be the only reviewer of its own work. At least one human reads every
  change before it merges.
- Do not paste the repository into a service that trains on it without saying so.
- AI-written issues, pull requests and comments follow the same rules as AI-written code:
  they must be about this project, and they must be true.

## What is not acceptable

- **Invented findings.** A report that describes a vulnerability, a crash or a failing
  test that does not exist is worse than no report: it costs time, and it teaches people
  to skim. See [SECURITY.md](SECURITY.md) for how this applies to security reports.
- **Bulk changes nobody read.** A pull request that touches many files because a model
  suggested it, with no explanation of why, will be closed.
- **Attribution by omission.** A change that hides which tool helped is not merged, even
  if the change itself is good.

## For maintainers

When reviewing, the trailer tells you what to ask about. A change marked `Assisted-by` is
not lower quality by definition, but the reviewer checks the reasoning rather than
trusting it: does the test actually exercise the code, does the comment match the
behaviour, does the commit message describe what is in the diff.
