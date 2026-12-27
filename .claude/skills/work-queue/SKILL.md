---
name: work-queue
description: Work through this fork's GitHub issues labelled agent-ready without the owner present - one issue at a time, each verified by the gate and a monitor check (tests or the together bench), with a report at the end. Use when the owner says to work the queue, run overnight, or run unattended.
---

# Work the queue (BF3 VR, the Great Destroyer fork)

The rules are in `docs/UNATTENDED.md`; read it first, and `docs/SAFETY.md`. This is the order of work.

## Start

1. `tools\agent\run.ps1 start -Note "<what this run is for>"`. If it says BF3 or VU was already running, the owner may
   be using it: take only issues that need no game or server (`no-game`, minus any that start our server).
2. `tools\check-env.ps1` (no MISSING line), then `tools\gate.ps1` on `vu/main`. If the gate is red on `vu/main`, stop the
   run and report: nothing may be built on a red base.
3. `gh issue list --label agent-ready --state open`. Order: the owner's list in `docs/ROADMAP.md`, then `priority:high`, then lowest number. Arguments to this
   skill (issue numbers) replace that list. `needs-headset` issues are taken only for the part the monitor can show.
   **No bench** (the owner says so at the start, or the client can't be brought to the front: the owner's own program
   holds it): take only issues labelled `no-game` (tests, a software graphics card, our server alone), in the same order,
   each after the issues its Notes name ("After #56"). A `bench` issue is not started then, and not counted as a failed
   attempt; say in the report which bench issues the `no-game` work has made ready.
4. Create `night/<yyyy-mm-dd>` from `vu/main` and the report file `docs/runs/<yyyy-mm-dd>.md` on it.

## Per issue

1. Read the issue and every comment, and the matching part of `docs/HANDOVER.md` and `docs/TOGETHER.md`. If it has no
   **Monitor check**, do not guess one: label it `agent-blocked`, comment what is missing, take the next.
2. Branch `<area>/<short-name>` from `vu/main`. Write the check first where possible (a test program, or the bench command
   and the expected line), see it fail, then make it pass.
3. `tools\gate.ps1` must be green.
4. Run the issue's monitor check live and keep the raw output. On the bench: `tools\together-bench.ps1 install` first
   (this build); it needs no wait for the owner to be idle (docs/SAFETY.md, rule 9). Put back every
   `weapon.txt` / `depth3d.txt` line and every `rcon` setting you changed; `stand off` at the end.
5. Start the `verifier` agent with the issue number and the branch. Fix what it rejects, then send the same verifier the
   fix's commit range to re-check (SendMessage), not a fresh one; a second rejection of the same point counts as a failed attempt.
6. Commit on the branch. Comment on the issue: what changed, the gate result, the monitor check with its output, what the
   headset must show. Add its row to `docs/HEADSET-CHECKS.md`. Label `ready-for-check`, remove `agent-ready`.
7. Merge the branch into `night/<date>` and run the gate there. If it turns red, undo that merge and note the conflict
   in the report.

Three failed attempts at one issue (gate red, monitor check wrong, verifier rejects): stop working on it. Leave the
branch, label `agent-blocked`, comment what was tried and what you would try next, take the next issue. The game or the
VU client crashing twice on one issue counts the same.

## When the queue runs dry

The owner wants the run to keep going (2026-12-02). With no `agent-ready` issue left (blocked ones count as done for this):

1. Look for more work, in this order: the open rows of `docs/research/together-parity.md`; what the run itself found
   (dead ends, a tool that misled, a test that skipped what it should check); `docs/ROADMAP.md`'s list; the original
   repository's new commits since the last merge (`git log vu/main..upstream/main`, read only: no fetch during a run, use
   what is there).
2. File each as its own issue with the agent-task template's sections, a real **Monitor check**, and the labels
   `agent-found` plus `agent-ready` (only with a monitor check the bench or a test can run; else `research` or
   `needs-headset` and not `agent-ready`). Check `gh issue list --state all` first: no duplicates.
3. Work them as above. Stop filing when three filed in a row ended `agent-blocked`: say so in the report.

## Learn as you go

- A dead end goes into the matching note in `docs/research/` or `docs/TOGETHER.md`, in one or two lines, when it happens.
- A tool that misled you goes into "Tool pitfalls" in `CLAUDE.md`.
- Every address or offset goes into `docs/research/` (with the bytes it was verified by) and, where code uses it, into a
  test that checks those bytes against `build\bf3_mem.exe`.
- If the same kind of failure happens twice, fix the tool or add a check to `tools\gate.ps1` (as its own issue branch)
  instead of working around it a third time.

## End

1. Finish `docs/runs/<date>.md`: issues done, issues blocked and why, every open headset check in the order to do them
   (foundations first, no limit on how many), whether the work is now stuck on the headset (nothing left that the
   monitor or a test can move), which branches to merge into `vu/main`, anything the owner must decide. Commit it on
   `night/<date>`.
2. Leave the test install on a build of `night/<date>` or as it was; `together-bench.ps1 stop`; stop the server only if
   this run started it; remove test lines from `weapon.txt`, `depth3d.txt`, `freehands.txt`.
3. `tools\agent\run.ps1 stop`.
4. Final message: the report's summary in plain language.

Never during a run: push, merge into `vu/main` or `main`, close issues, open pull requests, fetch or merge
upstream, package or release, change the server's setup, invite or mod list (bfvr-sync excepted), delete branches,
touch a game or client the owner started. The hooks refuse most of these; the rule holds for the rest too.
