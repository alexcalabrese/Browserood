# Browserood

A Blood package (`package.blood` plus `.blood` files in `src/`).

- Behaviour comes from `docs/spec.md`. If it doesn't cover a case, ask instead of guessing, and add the
  answer there.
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
- `site/` is the landing page (Astro, on Cloudflare Workers). After edits there run `npm run build` in it
  instead of the Blood checks. Publish it only when asked.
- Pull requests follow `.github/pull_request_template.md`. Screenshots use sample apps only.

## Design

The screens live in the Brilliant project `design/brilliant`: `main.bl` draws the app as it is today,
and `Styles/default.ds` holds the tokens. Follow https://brilliant.design/docs for canvas changes.

- **Reuse first.** Look in the `Components` section of `main.bl` before drawing. Place a linked copy
  (`inst`) and override only its content. The second time a part is needed, make it a component.
- **Variants, not lookalikes.** A missing state, tab or OS is a new `variant()` on the existing
  component.
- **Bind every value.** Colours, spacing, radii, strokes and sizes use tokens, and text uses a
  `typography.ui.*` style. Add a missing token to `default.ds` instead of typing a value.
- **Themes are modes.** The app has light and dark, so check both `theme(light)` and `theme(dark)`.
  Never draw separate components for light.
- **Use auto layout** for anything that grows, such as app names and lists.
- **Keep proposals apart.** Draw them on their own canvas. Change the screens in `main.bl` when the
  app changes, in the same PR.
- **Check the result.** Export the affected screens before and after and look at them: nothing else
  may change. Commit the `.bl`, `.ds` and `Assets/` files together. CI doesn't check the design.

### Images

- Reuse what is in `design/brilliant/Assets` first. Browser icons are the makers' own: never generate
  or redraw them. Screens, controls, text and icons stay editable in Brilliant or in code.
- For a new illustration or background in T3 Code, use a GPT model with its image generation skill.
  Other agents, Claude included, hand it over with `delegate_task` to the `codex` provider. This is a
  standing request from the owner, so don't ask each time.
- The delegate can't see your conversation. Give it the purpose, size on screen, background, absolute
  paths of any style references, and an absolute output path with a new versioned name (`empty-v2.png`).
- Look at the result at its real size before using it: clean edges, matching style, no stray text.
- If that isn't available, say so and ask. Don't switch to another generator, Brilliant's included, or
  to a paid API. Outside T3 Code, use the session's image tool and name it in the PR.
