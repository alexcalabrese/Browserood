## Change

<!-- One short paragraph: the problem and the resulting behaviour. Link the issue if there is one
     (Part of #N / Closes #N), or the PR this builds on. Then short bullet groups, such as
     "### Functionality", "### Visual alignment" and "### Tooling".
     Name the commit that contains the final change. -->

## Visual evidence

<!-- Required when anything on screen changes. Otherwise replace this whole section body with:
     No visual changes.
     - Design: the matching screen exported from design/brilliant, when the PR follows a design.
     - Before and after: real screenshots from the tested build. Sample apps and example.com links
       only, never someone's own app list or links. Look at each image before publishing it.
     - Use <img ... width="200"> (never wider than 240), at most 3 per row, in a table whose header
       row is the caption. Markdown images can't be sized, so don't use them.
     - One bold label above each table. Pair design, before and after where all three exist.
     - Commit images to docs/evidence/pr-N/ and use a commit-pinned URL:
       https://github.com/alexcalabrese/Browserood/blob/<sha>/docs/evidence/pr-N/<file>?raw=true
     - Check on GitHub that every image loads. State the platform and build under the heading. -->

**Window or flow name**

| Design | Before | After |
|:---:|:---:|:---:|
| <img src="…/design.png?raw=true" alt="Design" width="200" /> | <img src="…/before.png?raw=true" alt="Before" width="200" /> | <img src="…/after.png?raw=true" alt="After" width="200" /> |

## README and landing page

<!-- Required when the PR adds, changes or removes something people can see or do, or changes a number
     they quote, such as a size. Otherwise replace this whole section body with: No user-facing changes.
     Update both in this PR and say what changed. If one needs nothing, say why. -->

- **README:** <!-- text and docs/images -->
- **Landing page:** <!-- site/ and design/brilliant/Landing.bl, and whether it still has to be published -->

## Verification proof

<!-- Required for every PR, including drafts. Observations, not only a checklist. Keep these five
     bullets. -->

- **Tested source:** <!-- commit SHA; name any uncommitted changes in the build, such as a test harness -->
- **Environment/build:** <!-- OS version, compiler, Blood version and the build's hash -->
- **Passed:** <!-- `blood check --frozen`, `blood lint`, `blood test`, `blood build`, CI per platform or why it wasn't needed, and what was seen in the real window. Failures go under Gaps -->
- **Evidence:** <!-- logs under docs/evidence/pr-N/, with a one-line summary -->
- **Performance:** <!-- binary size, and idle CPU if the event loop changed. Docs-only: "n/a, no app code". -->

## Gaps and out of scope

<!-- Failed or deferred checks, what remains unverified (per platform), differences from the
     reference, and what this PR leaves out on purpose. Write "None." if none. Don't call the PR
     verified or ready while required evidence is missing. -->
