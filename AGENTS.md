# ASR-10 project agent instructions

At startup, confirm `git rev-parse --show-toplevel` and branch. For touchscreen-first work use `/home/gamer/worktrees/asr10-touchscreen-first` on `feature/asr10-touchscreen-first`; do not confuse it with ESP Lab/Force SDK, the V1.1 release worktree, or other research worktrees.

Read `agent_context/PROJECT_STATE.md`, then the relevant `DEVELOPMENT.md` or `QA.md`. Consult the linked evidence and `KNOWN_FACTS.md` before broader searches. Preserve pre-existing untracked `force_plugin/dist/candidates/` and never rebuild into or edit the frozen V1.1 candidate. Do not switch branches in dirty worktrees or use `git reset`/`git clean`.

Keep the touchscreen change limited to the stable VST ABI and verified presentation/routing behavior. Update only affected context entries after significant work. Distinguish verified emulator/desktop/package evidence from physical Force evidence. Do not add private ROMs, factory captures, assets, credentials, or logs. No device deployment without explicit authorization.
