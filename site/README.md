# The Browserood website

One static page, made with [Astro](https://astro.build) and served by Cloudflare Workers as static
files. Its design is `Landing.bl` in [design/brilliant](../design/brilliant).

It needs Node 22.23.4 or later.

```sh
npm install
npm run dev       # work on it at localhost:4321
npm run preview   # build it and serve it as Cloudflare does
npm run deploy    # build it and publish it: needs `npx wrangler login` once
```

It is published at [browserood.alexcalabrese.com](https://browserood.alexcalabrese.com), set in
`wrangler.jsonc` and `astro.config.mjs`.

## Dependencies

`overrides` in `package.json` gives `svgo`, which Astro uses, newer versions of `css-select` and
`css-what`, because the ones it asks for have known vulnerabilities. Remove it once `svgo` has caught up.

## Visit counter

Copy `.env.example` to `.env` and fill in the PostHog token. It is the same project as the portfolio's:
events from here have `site` set to `browserood`. Without a token there is no counter, and the footer
doesn't mention one. The PostHog project needs cookieless mode turned on, or it drops every event.

The counter records page visits and clicks on the download and GitHub links. It stores nothing in the
visitor's browser. Keep it that way: the footer promises it.

## Pictures

The logo and browser icons come from `icons/` and `design/brilliant/Assets`. `river.webp` and `glow.webp`
are the backgrounds of the Hero and Features frames, exported from Brilliant without the dark fades on top.
