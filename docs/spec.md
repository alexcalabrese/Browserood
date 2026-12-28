# Spec

This file is the source of truth for how Browserood behaves, and for what differs on macOS, Windows and
Linux.

## Behaviour

### Picker

- A frameless, always-on-top panel, 250 pt wide and 200 pt tall by default. The height can be
  resized (minimum 112) and is remembered.
- Opens near the pointer (offset -125, -30), kept inside the right and bottom edges of the display
  under the pointer. Appears on all workspaces and over full-screen apps.
- Lists the installed apps that are turned on, in the user's order, each with its name, hotkey and icon.
- Up and Down move between apps; Tab, Enter and Space keep their normal meaning.
- One app at most is highlighted: the last that the pointer or a key went to. Keys go on from it, and
  Enter opens it.
- The bottom bar shows the URL's host without `www.`, plus any port. One that's too long loses its
  start, not its end, because the end says whose site it is. Clicking it copies the full URL,
  notifies "URL copied to clipboard" and hides the picker.
- Hides on Escape, on losing focus and after opening an app.

| Input | Result |
|---|---|
| Click, or press the app's hotkey | Open the URL in that app |
| With Alt | Open it in the background |
| With Shift | Open it in a private window, if the app has a private argument |
| Cmd+C (Ctrl+C on Windows and Linux) | Copy the URL and hide |

Hotkeys match the physical key and display the character from the current keyboard layout. They're
ignored while Cmd is held.

### Apps

- The catalogue in `src/apps.blood` is fixed: app name, optional private argument, optional URL
  rewrite (Discord, Microsoft Teams, Pocket).
- On macOS it matches catalogue names against `.app` bundles in `/Applications` and
  `~/Applications`.
- Apps that disappear stay in the saved list, marked as not installed, so their order and hotkey
  come back if the app is reinstalled.
- Every app is on at first. The Apps tab has a switch on each one to leave it out of the picker. One
  that is off keeps its place and hotkey for later, but has no number and its hotkey does nothing.
- All of them can be off. The picker then says "All apps are turned off" in place of the list, with a
  "Turn On All Apps" button, which Enter also presses. It turns on every installed app and profile, and
  the picker stays open and lists them, so the link can be opened. The link can still be copied too.

### Chrome profiles

- Off by default. A switch in the preferences, under General, turns them on. While it's off, Chrome's
  files aren't read.
- Only for the stable Google Chrome so far, not for its Beta, Dev or Canary, nor other browsers.
- Each profile gets a row of its own, "Chrome – Work", with Chrome's icon, and can have a hotkey like an
  app.
- Profiles are always right after "Google Chrome", in the picker too. Moving it moves them along, and a
  profile only moves among the others. New ones go after them. Those that an older version left
  elsewhere go back under it.
- In the Apps tab they are indented, and an arrow on the "Google Chrome" row folds them away or shows
  them. They are shown at first, and the choice is remembered. It changes nothing in the picker, which
  isn't indented.
- Turning "Google Chrome" off takes its profiles out of the picker too. Their own switches can't be used
  meanwhile, and are as they were when it's back on.
- The "Google Chrome" row stays, and opens links as before, without choosing a profile.
- Each profile has its own switch in the Apps tab, like an app.
- Profiles with the same name are told apart by their account, or by their folder without one. Names
  are cut after 32 characters. In the picker a name may take two lines.
- Turned off, or deleted in Chrome, profiles keep their place and hotkey like apps that disappear.
- They come from `profile.info_cache` in the file `Local State` in Chrome's folder, in the order of
  `profile.profiles_order`. That leaves out the guest. The names are saved on this computer only.
- A link opens with `--profile-directory=` and the profile's folder. With Shift, it's a private window
  of that profile. A profile that is no longer in the file isn't opened, because Chrome would make a
  new folder for it.

| | Chrome's folder |
|---|---|
| macOS | `~/Library/Application Support/Google/Chrome` |
| Windows | `%LOCALAPPDATA%\Google\Chrome\User Data` |
| Linux | `$CHROME_USER_DATA_DIR`, or `google-chrome` in `$CHROME_CONFIG_HOME`, `$XDG_CONFIG_HOME` or `~/.config` |
| Flatpak | `~/.var/app/com.google.Chrome/config/google-chrome` |

### Asking for a star

- The picker asks for a star on GitHub on the 10th, 50th and 200th link, in a row between the apps and
  the bottom bar: "Enjoying it? Star it on GitHub", with a cross to close it. The window is 33 pt taller
  meanwhile, and the saved height stays as it is.
- It stops for good after a click on the row, on its cross, or on "Star on GitHub" in the About tab.
  Ignoring it counts as one of the three times. A factory reset doesn't start it again.
- Only links that open in an app count. Copied and dismissed links, links from "Restore recently closed
  URL" and Browserood's own pages don't, and none of the last two shows the row. Counting stops when
  there's nothing left to ask. If the count can't be saved, the link still opens.
- With no apps to list, there is no row. It waits for the next link.
- A click on the row changes the picker to the page on GitHub, so the user chooses where that opens.
  After an app is chosen, or after Escape or a copy, the picker is back at the link. The page opens
  right after the link does, or when the picker is dismissed. It can't open before: the browser would
  take the focus and close the picker.
- Going to another app from the page on GitHub closes the picker, as always. "Restore recently closed
  URL" brings the link back, not the page.
- Hotkeys, arrows and the highlight are for apps only, so they skip the row.
- The app doesn't know whether the user gave a star.

### Preferences (600 x 500)

- **General:** set as default browser, rescan apps, Chrome profiles, update status, factory reset with confirmation.
- **Apps:** drag to reorder, a switch to turn each app on or off, and one hotkey per app. Assigning a hotkey already in use takes it from
  the other app.
- **About:** version, homepage (the website), report an issue, and a card that asks for a star on GitHub.

### Background

- No Dock or taskbar entry. A tray icon offers "Restore recently closed URL", "Preferences...",
  "Check for Updates..." where the app can update itself, and "Quit".
- The first launch asks to become the default browser.
- A URL that arrives before the picker is ready is held, not dropped.
- Saved state: app order, hotkeys and installed flags, which apps are off, Chrome profiles and whether they are folded, picker height, how many links were opened and whether a star was asked for, and whether setup has run.
- Privacy: no data collection. The only network request is the update check.

### Details

- A hotkey only matches installed apps that are on.
- A Teams link is rewritten only if it starts with the Teams address.
- Only http and https links with a host are accepted.
- The picker stays inside all four edges of the usable screen, clear of the Dock and menu bar.
- The picker shows the apps it found last time at once, and looks for changes right after it's on
  screen. The preferences look when they open; Rescan is for apps installed since.
- On macOS, apps are found in the Applications folders and up to two folders down.
- Apps can also be reordered with Alt+Up and Alt+Down. While a hotkey is being set, Backspace clears
  it and Escape keeps the old one.
- An app without a hotkey of its own answers to its place in the list, 1 to 9. If another listed app
  has that number as its own hotkey, it stays with that app.
- The preferences can have the app start at login, off unless the user turns it on. The system keeps
  the setting, so it's right even when it's changed there. A factory reset turns it off.
- A factory reset asks inside the window, not in a separate dialog.
- The preferences are 800 x 548.
- The Themes tab offers nine colour themes, and a choice of light, dark or the system's setting, which
  is the default. Arrow keys try a theme in the preview, Enter or a click keeps it, and Escape goes back.
  A kept theme applies to both windows at once and is saved. Dracula is dark only.
- The look is Browserood's own: `src/themes.blood` holds the colours, `src/look.blood` the corners and
  icons, and `design/brilliant` the design. The picker's corners are round on macOS and Windows 11, and square on
  Windows 10 and Linux, where a thin line marks the edge on Linux.
- Where something round lies along the edge of something else round, its radius is the outer one minus
  the space between, so the curves are parallel. On macOS the picker's is 18 and its rows' 13.
- The logo is a globe in a drop: on a dark tile on macOS, where icons have one, and alone on Windows
  and Linux, where a dark tile would vanish on a dark taskbar. The macOS menu bar has it in one colour.
  `tools/icons.py` draws the icon files, and `src/logo.blood` the one on the About tab.
- After Escape or a copy, the app that was in front gets the focus back.

## Updates

The app looks for a new version by itself, and asks before it installs one.

- It looks once a day, and when the user clicks "Check Now" in the preferences or "Check for
  Updates..." in the menu. Once it finds one, both offer the update instead. On Linux it also looks
  shortly after each start.
- On macOS and Windows the question is a window, where the user can also put it off or skip that
  version. On macOS a box in it, off at first, installs later updates without asking. A factory reset
  turns that off again and forgets a skipped version.
- On Linux a notification says that there's a new version, and the button in the preferences installs it.
- After installing, the app starts again by itself.
- The check downloads one small file from the latest GitHub release, and sends nothing about the user
  beyond what any download does, such as the app's name and version.
- Every download is signed with a key that only the owner has. The app has the public half, in
  `native/update_key.h`, and refuses a download that was changed or signed with another key. While that
  file has no key, there's no check, no menu choice and no row in the preferences.
- An update is only ever to a later version, also when someone offers an old one under a new number.
- A copy in a folder that the user can't write to has no updates, because a package manager or an
  administrator looks after it.
- Version 0.1.0 has no updater, so it takes one last install by hand.

| | macOS | Windows | Linux |
|---|---|---|---|
| Looks, asks and checks | [Sparkle](https://sparkle-project.org) | [WinSparkle](https://winsparkle.org) | `native/linux_updates.c`, with the system's libcurl and OpenSSL; without them there are no updates |
| Installs | Sparkle | `native/win_updates.c` swaps the files in the app's folder | `native/linux_updates.c`, the same way |
| File it looks at | `appcast.xml`, signed | `appcast-windows.xml`, not signed, so the version inside the download is what counts | `update-linux.txt`, signed |

`tools/feeds.sh` writes and signs those files for a release.

Blood's own tools were the example for the behaviour. `blood update` looks only when asked and compares
SHA-256 digests. Hex and Crypt look by themselves, show the state in the settings, and restart when the
user says so. Hex relies on paid signatures on macOS and Windows, and Crypt won't replace a Mac app
without one, so Browserood signs its downloads itself. Blood's cryptography is unaudited, so it isn't
used here.

## Background on macOS

`native/mac.m` takes links, shows the menu bar icon and asks for the default browser;
`src/system.blood` declares it. Only the app bundle stays in the background. A bare binary shows the
picker once and exits.

## Background on Windows

`native/win.c` does the same for Windows, and also lists browsers, starts them and draws their icons.

- Windows starts a new copy for each link. That copy gives the link to the one already running, by
  `WM_COPYDATA`, and exits. Started without a link, it asks the running copy for the preferences.
- Browsers come from `Software\Clients\StartMenuInternet`, in HKCU and HKLM. Only those in the
  catalogue are shown, as on macOS. Browsers from the Microsoft Store and apps such as Teams aren't
  in that list, so they aren't found yet.
- `browserood_dress` has Windows round the picker's corners and draw a dark or light title bar, like
  the theme. Windows 10 has no round corners.
- The app registers itself for the current user only, the first time it runs or when asked in the
  preferences, and then opens its page in Settings. Windows doesn't let an app make itself the default.
- Alt opens the link normally, because Windows has no general way to open in the background.

## Background on Linux

`native/linux.c` keeps one running copy, starts browsers and deals with X11. `src/linux.blood` does the
rest with files, by the freedesktop.org rules.

- A new copy gives its link to the one already running through a socket in `$XDG_RUNTIME_DIR`, and
  exits once that copy says it took it. If that copy ends first, the new one takes its place. Without
  that folder there's no background copy: each start shows its window once and exits.
- There's no tray icon yet. The launcher entry offers Restore, Preferences and Quit instead, as
  `--restore`, `--preferences` and `--quit`. Started without a link, the app shows its preferences.
- The first launch adds the app's own entry to `~/.local/share/applications`. It doesn't become the
  default browser by itself, because Linux wouldn't ask the user: that waits for the button.
- The button uses `xdg-mime`, and `xdg-settings` only if that fails. Outside the big desktops,
  `xdg-settings` moves the `MimeType` line of the entry out of its group.
- Browsers are the entries that open https links and are in the catalogue, from the system, Flatpak
  and Snap. Icons are PNG files only.
- On X11 the app asks the window manager for no frame and for the keyboard. On Wayland it takes the
  keyboard for the picker if the desktop has layer-shell, as Sway does. There, clicking elsewhere may
  not hide the picker; Escape does. Without layer-shell, as on GNOME, the desktop decides where the
  picker opens and whether it stays on top.
- The desktop's light or dark setting is looked at after the picker is on screen and when the
  preferences open, not while they're open. The app is dark if the desktop doesn't say.
- Alt opens the link normally, as on Windows.

## Hotkeys

`ui` reports characters, so `src/keys.blood` reads the raw window events. macOS and Windows give the
hardware code with chords and key releases, so a plain hotkey acts when the key comes up. Linux
gives no hardware code, so there it goes by the character, as if on a US layout. The picker and the
preferences show each key's US face for now, not the character from the current layout.

## Per platform

`ui` provides windows, floating panels, input and text on all three systems. No support for the rows
marked † was found in Blood 0.0.25's `ui`, so expect a small native shim for each OS.

| Need | macOS | Windows | Linux |
|---|---|---|---|
| Receive a URL † | `kAEGetURL` Apple Event to an app bundle | URL as a command-line argument | URL as a command-line argument (`%u`) |
| Reach the running copy | Handled by the system | `WM_COPYDATA` to its hidden window | Unix socket |
| Become the default browser † | Ask through `NSWorkspace` | Register in the registry, then open Settings; Windows makes the user choose | `.desktop` file, then `xdg-mime` |
| See whether the system is dark | `AppleInterfaceStyle` in the user's defaults | `AppsUseLightTheme` in the user's registry | GNOME's `color-scheme`, by `gsettings`; `kdeglobals` on KDE |
| Start at login | `SMAppService` | `Run` key in the user's registry, with `--hidden` | Entry in `~/.config/autostart`, with `--hidden` |
| Find browsers | Bundles in the Applications folders | `Software\Clients\StartMenuInternet` in HKLM and HKCU | `.desktop` files that handle `x-scheme-handler/https` |
| Open a URL | `open -a` | Start the browser's executable | Run the `.desktop` file's `Exec` line |
| Open in the background | `open --background` | No general equivalent | No general equivalent |
| Tray † | `NSStatusItem` | `Shell_NotifyIcon` | Not yet: StatusNotifierItem over D-Bus; some desktops need an extension |
| Place the picker at the pointer | Yes | Yes | X11 yes; Wayland no, it doesn't tell where the pointer is |
| Package | A `.dmg`, without a paid signature for now | A `.zip` with the `.exe` for now; an installer later | A `.tar.gz` for now; `.deb`, AppImage or similar later |

The catalogue needs an identifier per platform, because its names are macOS app names.

## Build order

1. Repository, toolchain and CI on all three platforms.
2. Shared core with no OS access: catalogue, URL rewriting, saved state, hotkeys, launch arguments.
3. Picker window over the core, tested headless.
4. macOS end to end: bundle, receive URL, find and open apps, default browser, tray.
5. Windows and Linux, one at a time.
6. Preferences, icons, updates and packaging.
