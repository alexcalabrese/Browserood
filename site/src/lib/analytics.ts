// Counts visits and clicks on the download and GitHub links, and nothing else.
// cookieless_mode "always" stores nothing in the visitor's browser: no cookies, no local storage.
import { PUBLIC_POSTHOG_HOST, PUBLIC_POSTHOG_PROJECT_TOKEN } from "astro:env/client";

// Only the page, never what comes after "?" or "#".
const clean = (value: string) => {
  try {
    const { origin, pathname } = new URL(value);
    return origin + pathname;
  } catch {
    return "";
  }
};

async function start(key: string) {
  const { default: posthog } = await import("posthog-js/dist/module.slim");
  posthog.init(key, {
    api_host: PUBLIC_POSTHOG_HOST,
    cookieless_mode: "always",
    person_profiles: "never",
    respect_dnt: true,
    capture_pageview: true,
    capture_pageleave: false,
    autocapture: false,
    rageclick: false,
    capture_dead_clicks: false,
    capture_heatmaps: false,
    capture_performance: false,
    capture_exceptions: false,
    disable_session_recording: true,
    disable_surveys: true,
    disable_external_dependency_loading: true,
    advanced_disable_flags: true,
    property_denylist: ["$ip"],
    // The portfolio shares this PostHog project, and tells its own events apart the same way.
    loaded: (client) =>
      client.register({
        site: "browserood",
        analytics_environment:
          location.hostname === "browserood.alexcalabrese.com" ? "production" : "test",
      }),
    before_send: (event) => {
      for (const key of ["$current_url", "$referrer"]) {
        const value: unknown = event?.properties[key];
        if (event && typeof value === "string" && value !== "$direct") event.properties[key] = clean(value);
      }
      return event;
    },
  });
  return posthog;
}

if (PUBLIC_POSTHOG_PROJECT_TOKEN) {
  const key = PUBLIC_POSTHOG_PROJECT_TOKEN;
  let started: ReturnType<typeof start> | undefined;
  const ready = () => (started ??= start(key));

  // The page comes first. A blocked or failed counter must never show up as an error.
  const later = () => void ready().catch(() => {});
  if ("requestIdleCallback" in window) requestIdleCallback(later, { timeout: 3000 });
  else setTimeout(later, 1000);

  document.addEventListener("click", (event) => {
    const link = event.target instanceof Element && event.target.closest<HTMLElement>("[data-track]");
    if (!link) return;
    const { track, system, place } = link.dataset;
    ready()
      .then((posthog) =>
        posthog.capture(`${track} link clicked`, { system, place }, { transport: "sendBeacon" }),
      )
      .catch(() => {});
  });
}
