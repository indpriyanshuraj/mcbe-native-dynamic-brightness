#!/usr/bin/env python3
"""Publish website/dist into site/ on a branch, through the API.

Two constraints shape this:
  - the main ruleset requires signed commits, and only commits made through
    createCommitOnBranch come back signed, so git and the plain Git Data API are both out;
  - the site is regenerated wholesale, so paths that no longer exist must be deleted
    rather than left behind.

Usage: publish_site.py --dist website/dist --target site --branch main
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


def graphql(payload: dict) -> dict:
    result = subprocess.run(
        ["gh", "api", "graphql", "--input", "-"],
        input=json.dumps(payload),
        capture_output=True,
        text=True,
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


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--dist", required=True, type=Path)
    parser.add_argument("--target", default="site")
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

    # Anything already under the target that this build did not produce is deleted, so a
    # removed doc page does not stay published.
    tree = gh(f"repos/{repository}/git/trees/{head_sha}?recursive=1")
    deletions = [
        {"path": node["path"]}
        for node in tree.get("tree", [])
        if node["type"] == "blob"
        and node["path"].startswith(f"{args.target}/")
        and node["path"] not in published
    ]

    owner, name = repository.split("/")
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
