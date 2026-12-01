---
name: Task for an unattended run
about: A change the agent can build and verify without the owner (docs/UNATTENDED.md)
labels: agent-ready
---

## Goal
<!-- One or two sentences: what is different for the player (or for the others seeing a VR player) when this is done. -->

## Monitor check
<!-- Required. A command and what it must show, runnable without the headset. Examples:
     - test program `posewiretest` has a check for X and passes (`tools\gate.ps1 -Only posewiretest`)
     - `tools\together-bench.ps1 stand on`, then `rcon bfvr.sync report` shows `clamped 0`
     - `tools\together-bench.ps1 log 'menu'` shows `menu: 16:9` after a death
     - `tools\together-bench.ps1 shot <file>` shows the stand-in's left hand on the handguard (describe what must be visible)
     Without this the issue is not agent-ready. -->

## Headset check
<!-- One line the owner can do in a minute: what to do, what should be seen. -->

## Out of scope
<!-- What must not change. The campaign's behaviour is out of scope unless named here. -->

## Notes
<!-- Where to start: files, docs/research or docs/TOGETHER.md sections, related issues. -->
