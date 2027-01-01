# Unattended runs

How the agent works through a list of issues while the owner is away, and how the owner checks the result afterwards.
Rules that matter are enforced by scripts and hooks, not by this text. The method is bf4-vr's (`docs/UNATTENDED.md` there),
fitted to this fork: a 32-bit build with test programs instead of ctest, the together bench instead of BF4-VR's pipe,
`dev` as the working branch and the original repository (upstream) never written to.

## The idea

| Part | Where it lives | Who owns it |
| --- | --- | --- |
| Queue | This fork's GitHub issues labelled `agent-ready` | Owner writes or approves each one |
| Loop | The skill `/work-queue` (`.claude/skills/work-queue/SKILL.md`) | Agent |
| Proof | `tools\gate.ps1`, the issue's monitor check, the `verifier` agent (`.claude/agents/verifier.md`) | Agent, checked by scripts |
| Limits | Hooks in `.claude/settings.json` (`tools/agent/`), `tools/githooks/pre-commit` | Scripts |
| Result | Branch `night/<date>`, `docs/runs/<date>.md`, labels `ready-for-check` / `agent-blocked` | Owner reviews |
| Memory | `docs/research/`, `docs/TOGETHER.md`, `docs/HANDOVER.md`, `CLAUDE.md` "Tool pitfalls", issue comments | Agent writes, everyone reads |

State lives in issues and files, never in the conversation: a session that is restarted or loses its context continues
from the labels, the branches and the run report.

## Before leaving (owner)

1. Label the issues to work on `agent-ready` (`priority:high` goes first). Each needs a **Monitor check**: a command and
   what it must show, without the headset. The issue templates ask for it. An issue without one is skipped.
2. Close Battlefield 6 and any EasyAntiCheat game. Close BF3 and VU too, or leave them and accept that the run will not
   touch them (it then takes only issues that need no game: those labelled `no-game`). The bench takes the focus
   whenever it runs (no owner guard since 2026-12-06): say at the start if it may not (you're playing), and the run takes
   only `no-game` issues, leaving `bench` ones for later.
3. Start a session **in this folder** (`bf3-vr-gd`, so `.claude/` and its hooks load) in **auto** permission mode and type
   `/work-queue` (optionally with issue numbers). Keep the PC awake (Claude desktop: keep-awake setting).

## What the agent does

One issue at a time, each on its own branch from `dev`:

1. Check first: a test program or the monitor check, seen failing.
2. Change, then `tools\gate.ps1` green.
3. Monitor check live, with the raw output kept: a test's lines, or the together bench (`tools\together-bench.ps1`: our
   server with peaceful bots, the client joined with the mod, worked from the monitor).
4. The `verifier` agent, which has not seen the work, reads the issue, the diff and the evidence. After a rejection the same
   verifier re-checks the fix (only its rejected points), rather than a fresh one starting over.
5. Commit, evidence as an issue comment, a row in `docs/HEADSET-CHECKS.md`, label `ready-for-check`.
6. Merge into `night/<date>`, gate again there.

Three failed attempts on one issue: the branch is left as it is, the issue gets `agent-blocked` and a comment with what
was tried and what to try next. Then the next issue.

## The gate

`tools\gate.ps1` (about 2 minutes when little changed; the first build in a fresh checkout takes longer):

- no dumps, executables, game files, screenshots, logs or the server's secrets in the tree;
- the 32-bit Release build (DLL, injector, every tool and test) without warnings, into `build-gate\` (never `build\`: the
  game may hold `build\bf3vr.dll`, and `build\` is what the owner plays);
- every program `CMakeLists.txt` names `*test` (but `xrtest` and `playtest`) exits 0, run from the project's folder so
  the dumps and recordings in `build\` are found; each SKIPs what it lacks. Up to four run at once; those that
  write files run one after another beside them, and those that time something alone at the end (2026-12-25; the gate
  finds which by each test's source);
- of those, only the ones something changed for since they last passed: their program, or a file, dump or recording their sources
  name (`tools/agent/testkeys.ps1`; 2027-01-01). `tools\gate.ps1 -All` runs every one, and guntopstest and deskguntest in full (else
  only their rows that count): before a release, and after merging the original's updates;
- the PowerShell tools parse.

One gate at a time on this PC (#52; a `Global\bf3vr-gate` lock, every logon session): a second gate, in any checkout or copy, waits for the
first ("another gate is running on this PC: waiting for it"); it lets the lock go however it ends, a killed one leaves it to the next. Four
gates at once (a run's verifiers) made a timing check read 14 times its normal. Every timing check whose limit is less than twenty times its
normal value holds it against `tools/loadscale.h`'s reference, timed beside it, so load from anything (the game, a build) moves both; a new
timing check does the same unless its margin is twenty times or more. recoilruntest runs on a clock of its own.

`tools\gate-known.txt` lists tests that fail on `dev` for a reason of this PC, each with its issue and the most
failures allowed: up to that count the gate says KNOWN; one more is red. A fix removes its line.

The result is stamped with a hash of the sources (`.claude\gate.json`). `tools\gate.ps1 -Status` says whether the last
result still matches them. A commit or a document change does not make it stale. `-Only <test>,<test>` runs a few tests
after the build for a quick look (not stamped).

## What is enforced, and how

| Rule | Enforced by | When |
| --- | --- | --- |
| No game, server, injector, memory or RE tool (REA too) beside Battlefield 6 / EasyAntiCheat | `tools/agent/pre-command.ps1` | Always |
| Commit hooks are never skipped | `pre-command.ps1` | Always |
| Nothing pushed to, and no issue, label or PR written on, the original repository | `pre-command.ps1` | Always |
| `gh pr create` names this fork | `pre-command.ps1` | Always |
| The server key, passwords and join link are never printed | `pre-command.ps1` | Always |
| No commit, cherry-pick or rebase on `main`; no merge into it but `--ff-only upstream/main` | `pre-command.ps1` | Always |
| No dumps, executables, screenshots, logs or secrets in a commit | `tools/githooks/pre-commit` | Always |
| No push, no PR, no closing issues, no destructive git | `pre-command.ps1` | During a run |
| An issue a run files carries `agent-found` (the run files new work when the queue runs dry: the skill's "When the queue runs dry") | `pre-command.ps1` | During a run |
| No commit, merge or rebase on `dev` or `vu/main` | `pre-command.ps1` | During a run |
| No fetch or merge of upstream, no package or release | `pre-command.ps1` | During a run |
| The server's setup, invite, bots and mod list stay as they are (bfvr-sync may be installed) | `pre-command.ps1` | During a run |
| A turn cannot end with the gate red or stale | `tools/agent/stop-check.ps1` | During a run |

"During a run" means between `tools\agent\run.ps1 start` and `stop` (the mark is `.claude\run-active.json`, not
committed). Outside a run the hooks stay out of the way.

Honest limits of the enforcement:

- The stop hook objects once per stop. An agent that cannot get the gate green is then allowed to end its turn, so that a
  hopeless task is parked as `agent-blocked` instead of looping all night.
- The hooks match command text. They stop mistakes, not a determined bypass.
- That the client joins only our own server is the mod's guard (`src/together.h`: servers named in `bf3vr.ini`
  `[together] servers`) and `vu-server.ps1 join`, not a hook.
- The permission list in `.claude/settings.json` covers the usual commands. The first long run will show which prompts
  are still missing; add them there.
- New hooks and permissions load when a session starts. A session that was open before they were written does not have
  them. A session opened in a parent folder (`hobby\bf3-vr`) does not have them either.

## After returning (owner)

1. Read `docs/runs/<date>.md` on `night/<date>`: done, blocked, and the headset checks in order.
2. Build `night/<date>` (`build.bat`, or `tools\together-bench.ps1 install` for the together test install); do the
   headset checks in the report's order (all of them; the owner takes the headset when the work can't move without it). Name results by their number in `docs/HEADSET-CHECKS.md` ("12 works, 15 still blurry").
3. Say which branches to merge into `dev`. Blocked issues: answer the question in the comment, or re-label
   `agent-ready` with a better monitor check.

## Writing issues that work unattended

- **One outcome per issue.** "VR players' fingers curl with the grip for the others" not "better hands".
- **A check the monitor can show.** A test program's check, a bench `status` or `log` line, an `rcon bfvr.sync` answer, a
  `shot` with a named thing in a named place. What only the headset can judge goes under "Headset check".
- **Reverse engineering: one question, and the evidence that answers it.** An address with its bytes, a value that
  changes as predicted, or a documented "not possible because". Use the RE template.
- **Say what must not change.** The agent treats everything else as allowed. The campaign's behaviour is out of scope
  unless named.
- **Order dependent work.** If B needs A, say so in B; the loop takes the lower number first.

## Limits of the method

- How something looks or feels in the headset cannot be checked by the agent. Such work ends at `ready-for-check`, never
  at "done".
- With nobody in the headset there is no OpenXR session: no controllers, so hands aren't placed and `input::Sync` doesn't
  run (#25 is about that). Use the stand-in's made-up poses and log lines that run outside `Sync`.
- The game is the fragile part: the EA app shows prompts, the game crashes, and the owner's own mouse and keyboard reach
  it. Two crashes on one issue park it. A game or client that was already running when the run started is never touched.
- The usage limit of the Claude plan can pause a long run. The state is in the issues, so a new session with
  `/work-queue` continues it.
