# Browserood

A Blood package (`package.blood` plus `.blood` files in `src/`).

- Behaviour comes from `docs/spec.md`. The source of truth behind it is Browserosaurus at the commit
  named there: read that code before guessing.
- Blood is pre-alpha and changes often. Trust `blood guide` (`std`, `ui`, `ffi`, `effects`, `traps`)
  and `~/.blood/default/share/skill/SKILL.md` over memory.
- After edits run `blood check`, `blood lint` and `blood test`.
- All three platforms must keep building. Put OS-specific code behind a service with one layer per
  OS, so the shared code stays testable with an in-memory layer.
- URLs are untrusted input. Pass them to processes as a separate argument, never through a shell.
- Pull requests follow `.github/pull_request_template.md`. Screenshots use sample apps only.
