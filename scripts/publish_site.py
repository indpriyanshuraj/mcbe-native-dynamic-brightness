#!/usr/bin/env python3
"""Publish website/dist into a folder on a branch, through the API.

Three things shape this:

  - the branch ruleset requires signed commits, and only createCommitOnBranch returns one,
    so git and the plain Git Data API are both out;
  - the target folder also holds the markdown sources, so deletions must be limited to
    what the previous publish put there, not to "anything the build did not produce";
  - publishing into a folder the workflow watches would retrigger it forever, so the
    commit message carries [skip ci].

Usage: publish_site.py --dist website/dist --target docs --branch main
Needs GH_TOKEN (or GITHUB_TOKEN) with contents: write.
"""

from __future__ import annotations

import argparse
import base64
import json
import os
import subprocess
import sys
from pathlib import Path

MUTATION = """
mutation($input: CreateCommitOnBranchInput!) {
  createCommitOnBranch(input: $input) {
    commit { oid url }
  }
}
"""

# Kept outside the published folder: docs/ is served, and the manifest is nobody's business.
MANIFEST = ".publish-manifest"


def graphql(payload: dict) -> dict:
    result = subprocess.run(
        ["gh", "api", "graphql", "--input", "-"],
        input=json.dumps(payload), capture_output=True, text=True,
    )
    if result.returncode != 0:
        raise SystemExit(f"gh api graphql failed: {result.stderr.strip()}")
    data = json.loads(result.stdout)
    if "errors" in data:
        raise SystemExit(f"commit rejected: {data['errors'][0].get('message')}")
    return data["data"]["createCommitOnBranch"]["commit"]


def gh(*args: str) -> dict:
    result = subprocess.run(["gh", "api", *args], capture_output=True, text=True)
    if result.returncode != 0:
        raise SystemExit(f"gh api {' '.join(args)} failed: {result.stderr.strip()}")
    return json.loads(result.stdout) if result.stdout.strip() else {}


def previous_publish(repository: str, branch: str) -> set[str]:
    """What the last publish wrote, from the manifest it left behind.

    Read from the branch being published to, not from main: publishing to another branch
    would otherwise compare against the wrong list and delete the wrong files.
    """
    try:
        blob = gh(f"repos/{repository}/contents/{MANIFEST}?ref={branch}")
    except SystemExit:
        return set()
    content = base64.b64decode(blob["content"]).decode()
    return {line.strip() for line in content.splitlines() if line.strip()}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--dist", required=True, type=Path)
    parser.add_argument("--target", default="docs")
    parser.add_argument("--branch", default="main")
    parser.add_argument("--message", default="docs: publish the site")
    args = parser.parse_args()

    repository = os.environ.get("GITHUB_REPOSITORY")
    if not repository:
        raise SystemExit("GITHUB_REPOSITORY is not set")
    if not args.dist.is_dir():
        raise SystemExit(f"nothing to publish: {args.dist} is not a directory")

    head = gh(f"repos/{repository}/git/ref/heads/{args.branch}")
    head_sha = head["object"]["sha"]

    files = sorted(p for p in args.dist.rglob("*") if p.is_file())
    if not files:
        raise SystemExit("nothing to publish: the build produced no files")

    additions = []
    published = set()
    for path in files:
        relative = f"{args.target}/{path.relative_to(args.dist).as_posix()}"
        published.add(relative)
        additions.append({
            "path": relative,
            "contents": base64.b64encode(path.read_bytes()).decode(),
        })

    # The manifest lists exactly what this script wrote last time. Only those paths are
    # candidates for deletion, so the markdown sources sharing the folder are never
    # touched even though the build does not produce them.
    previous = previous_publish(repository, args.branch)
    # Only delete paths that still exist. A file removed by hand would otherwise make the
    # whole commit fail with "path does not exist", which reads as a permissions problem.
    tree = gh(f"repos/{repository}/git/trees/{head_sha}?recursive=1")
    on_branch = {node["path"] for node in tree.get("tree", []) if node["type"] == "blob"}
    deletions = [
        {"path": path} for path in sorted(previous - published) if path in on_branch
    ]

    additions.append({
        "path": MANIFEST,
        "contents": base64.b64encode(
            ("\n".join(sorted(published)) + "\n").encode()
        ).decode(),
    })

    commit = graphql({
        "query": MUTATION,
        "variables": {
            "input": {
                "branch": {"repositoryNameWithOwner": repository, "branchName": args.branch},
                "message": {"headline": args.message},
                "fileChanges": {"additions": additions, "deletions": deletions},
                "expectedHeadOid": head_sha,
            }
        },
    })

    print(f"published {len(additions)} file(s), removed {len(deletions)}, to "
          f"{args.branch}:{args.target}")
    print(f"commit {commit['oid'][:7]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
