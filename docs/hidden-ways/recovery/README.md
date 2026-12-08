# Hidden Ways 002 — recovered implementation history

This branch preserves the actual local Git history recovered after the execution environment went offline. It is a recovery archive, not a qualified game package. No merge, Ready transition, physical acceptance or public release is authorized.

The bundle contains the parent and all three actual specialist branches, including authored routes, mechanisms, landscapes, storage, UI and tests. Its original commit objects and IDs are retained exactly. The prerequisite is the qualified predecessor commit `3254d833604b06a920aeffe15b0194da48108d91` (tree `9b2dd7202f1c742aa6ca06b892bbbeddea493ba1`).

## Verify and recover

Clone the repository including that predecessor, download the bundle, verify its SHA-256 against `manifest.json`, then run:

```sh
git bundle verify CYD-WANDER-hidden-ways-002.bundle
git fetch ./CYD-WANDER-hidden-ways-002.bundle 'refs/heads/*:refs/heads/recovered/*'
```

`parent-worktree.patch` preserves the tracked, uncommitted parent changes against the parent head named in the manifest. The untracked `tools/browser_hidden.py` was empty at recovery; its zero-byte snapshot is recorded rather than represented as a functioning test. Review and apply the patch only to a checkout of its recorded base before integrating later specialist commits.

## Qualification boundary

The environment returned with the source and Git objects intact. Its `/tmp` generated builds, toolchain caches and browser caches had been cleared. Direct Git push lacked credentials, so the connected GitHub Git-data API is used to preserve these actual bytes. The publishing commit on this archive branch has its own identity; it does not replace or impersonate any original local commit.

There are executed checkpoint tests in the retained history, but no single cumulative final head has completed all required native, browser, target, package and physical gates. The predecessor branch is unchanged. Subsequent source integration and independently verified packages must identify their own exact commits and trees.
