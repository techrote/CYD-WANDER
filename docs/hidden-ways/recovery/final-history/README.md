# Recovered Hidden Ways engineering history

This bundle preserves the actual original local Git commits after the executor
recovered, plus the actual published candidate. It is source history, not an
offline browser or flash package.

The published Draft candidate is
`9a2068a58410f474e3df8bc3e4e457bd9d35254a`, tree
`af8e6a1ed3c5e7e3e15b11d503eef86cc69e20e6`.
The source tree is byte-identical to the retained local integration commit
`d2b0f51ae9a79ad5cd5c2d608ab0f4b32af2b065`. GitHub's Git-data API creates a
distinct commit identity; this bundle retains the original authoring, interface,
terrain, controller, browser, storage and evidence commits without reconstructing
or inventing their contents.

Bundle: `CYD-WANDER-hidden-ways-002-recovered-history.bundle`
Bytes: **3674973**
SHA-256: `94dce786a6d2b6b2821e9f073904c893712c2b2edf83b6da913b88b5b30b65d1`

The bundle is incremental from qualified predecessor
`3254d833604b06a920aeffe15b0194da48108d91` and was verified by `git bundle verify`.
Clone the repository or obtain that prerequisite commit first. In that clone:

```sh
git bundle verify CYD-WANDER-hidden-ways-002-recovered-history.bundle
git fetch CYD-WANDER-hidden-ways-002-recovered-history.bundle 'refs/heads/*:refs/remotes/recovered-hidden/*'
git switch --detach recovered-hidden/integration/hidden-ways-002-candidate
```

The parent worktree's original uncommitted patch and first recovery bundle remain
in the parent recovery directory. The cumulative source already includes the
retained parent changes. The zero-byte initial browser_hidden.py snapshot was
not treated as an implemented driver; the actual browser witness was authored,
committed and executed after recovery.

The original A runtime `d52e9ef`, B capture `7ca6450`, all three specialist
branches and the recovered cumulative candidate are included. Historical
screenshots and logs keep their recorded source identity. Current hosted results
and package identities belong to Draft PR #2 and its exact commit/run, not to a
renamed older archive.

Disposition remains **Experimental / Draft / HOLD**. No merge, Ready transition,
public release or physical device operation is authorized by this checkpoint.
