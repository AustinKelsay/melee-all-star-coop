# Can the same two friends play two CPU teams in one room?

Type: task

Status: open

Blocked by: none

## Question

Can two remote clients, including Linux, finish a private 2v2, change the bot pairing and finish another without reconnecting?

Follow the [Arena check](../../../docs/arena-check.md). Record the version, mode, teams, results and any manual steps. Missing access to a second peer leaves the question open. If the attempt fails reproducibly, capture the first failure and name the next candidate to test.

## Comments

2026-12-11 — **Blocked on a second remote player.** The [Linux smoke test](../../../docs/arena-check.md) completed on Melee Unlocked v1.0.70, with two headless clients on one host. No live room codes, public matchmaking or remote machines were used.

- Ran `tools/arena-smoke.sh <local-disc>` after verifying the release archive. Both clients logged the same stage, seed, two scripted human slots on team 0, two 20XX CPUs on team 1 (character IDs 2 and 20), a CPU win after 1,335 frames and zero desyncs.
- Separately compared the last post-frame record per player and frame in the two local replays. All 4,468 shared observations agreed on character, action, position, facing, damage and stocks. The CPUs used 33 and 35 distinct action states and ended with three stocks each. This exercises the default stock rules, independent of the one-stock campaign rehearsal.
- The host counted one game but refused the scripted changes to IDs 9 and 7. The [test plan](https://github.com/Hero88go/melee-unlocked/blob/v1.0.70/port/runtime/hle/slippi_arena.cpp#L3585-L3592) calls the add-only operation. The [menu action](https://github.com/Hero88go/melee-unlocked/blob/v1.0.70/port/runtime/hle/slippi_arena.cpp#L485-L506) can edit a bot between games. These distinct paths explain why the command alone cannot settle the question.
- Next, run the remote procedure in both host orders and change each existing CPU via the menu. If Arena itself fails, try YouGame Friends with the same criteria. Keep the transition ticket blocked until the remote result is known.

2026-12-11 — The [local transition test](03-local-transition.md) now edits both bots via the menu action and plays again in one room. The test host issues both edits. Two remote owners using their own menus still need to repeat the baseline on the unmodified release.

2026-12-11 — [Two independent clients](04-two-players.md) passed both local host orders, including the guest sending its own CPU change through the room link. The two-computer baseline still requires separate players on an unmodified build.
