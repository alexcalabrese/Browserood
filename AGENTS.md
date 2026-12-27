# Browserood

A Blood package (`package.blood` plus `.blood` files in `src/`).

- Behaviour comes from `docs/spec.md`. The source of truth behind it is Browserosaurus at the commit
  named there: read that code before guessing.
- Blood is pre-alpha and changes often. Trust `blood guide` (`std`, `ui`, `ffi`, `effects`, `traps`)
  and `~/.blood/default/share/skill/SKILL.md` over memory.
- After edits run `blood check`, `blood lint` and `blood test`.
- All three platforms must keep building. Put OS-specific code behind a service with one layer per
  OS, so the shared code stays testable with an in-memory layer.
- CI never starts by itself: the Actions quota is small, and macOS costs ten times as much as Linux.
  Start it with `gh workflow run ci.yml --ref <branch>` only when a change could behave differently
  on another OS: `native/`, a per-OS layer, `package.blood`, build scripts or the workflow. Run it
  once, on the final commit, before merging. Shared code, design and docs need only the local
  checks. Don't add automatic triggers, throwaway ones included, without asking.
- URLs are untrusted input. Pass them to processes as a separate argument, never through a shell.
- Pull requests follow `.github/pull_request_template.md`. Screenshots use sample apps only.
