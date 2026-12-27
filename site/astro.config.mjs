import { defineConfig, envField, fontProviders } from "astro/config";

export default defineConfig({
  site: "https://browserood.alexcalabrese.com",
  env: {
    schema: {
      PUBLIC_POSTHOG_PROJECT_TOKEN: envField.string({ context: "client", access: "public", optional: true }),
      PUBLIC_POSTHOG_HOST: envField.string({
        context: "client",
        access: "public",
        default: "https://eu.i.posthog.com",
      }),
    },
  },
  fonts: [
    {
      provider: fontProviders.fontsource(),
      name: "Newsreader",
      cssVariable: "--font-serif",
      weights: [400],
      styles: ["normal"],
      subsets: ["latin"],
      fallbacks: ["Georgia", "serif"],
    },
  ],
  // The logo and the browser icons are the app's own files, one level up.
  vite: { server: { fs: { allow: [".."] } } },
});
