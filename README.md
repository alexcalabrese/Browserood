<div align="center">

<img src="icons/macos.svg" width="128" alt="">

# Browserood

### The browser picker that's there before you blink

**Ready in about 8 ms · A 2.2 MB download**

For macOS, Windows and Linux

[Why it's fast](#small-and-fast) · [Install](#install) · [How to use it](#how-to-use-it) · [Themes](#themes) · [Develop](#develop)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/hero-dark.png">
  <img src="docs/images/hero-light.png" width="840" alt="The Browserood picker in three themes, listing Firefox, Google Chrome, Microsoft Edge and Safari">
</picture>

</div>

Work links in one browser, personal ones in another? Make Browserood your default browser. When you
click a link in any app, a small window appears and you choose where it opens.

- **Instant:** the picker is ready about 8 milliseconds after your link arrives.
- **Tiny:** the whole Mac app is a 2.2 MB download, smaller than many photos.
- **Easy:** one click or one key, and it opens right where your pointer is.
- **Yours:** put your apps in any order, give each its own key, and choose from nine themes.
- **Chrome profiles:** give your work and personal profiles a row each, so a link opens in the right one.
- **Quiet:** it waits in the background. Its only network request is a daily look for a new version.

> [!NOTE]
> Browserood is young. It works on all three systems, and updates itself from version 0.2.0 on.

## See it

<img src="docs/images/demo.webp" width="840" alt="A link in a chat is clicked and the picker opens at the pointer. A browser is chosen with a click, then with a key, and the themes are changed in Preferences.">

## Small and fast

| About 8 ms | 2.2 MB |
|:---:|:---:|
| from your link arriving to the picker being drawn | to download the whole Mac app |

Browserood is a native program, with no web browser packed inside. It waits in the background and
remembers your apps, so a link has nothing to wait for.

<sub>Measured on a MacBook Pro with M4 Pro and macOS 15.8.5, with Browserood already running: a median of
6 to 8 ms and at most about 10 ms, over two runs of 33 links. The app you click in and your display add
a little of their own. Once installed, the Mac app takes up 4.1 MB, 1.2 MB of it for installing updates.
The Windows download is 2.5 MB, and the Linux one is 4.5 MB because it brings a graphics library. [All the numbers](docs/evidence/pr-24/speed.txt).</sub>

## How to use it

| To | Do this |
|---|---|
| Open the link | Click an app, or press its key |
| Move through the list | <kbd>↑</kbd> <kbd>↓</kbd>, then <kbd>Enter</kbd> |
| Open it in the background (macOS) | Hold <kbd>Alt</kbd> (<kbd>⌥ Option</kbd>) |
| Open it in a private window, if the browser allows it | Hold <kbd>Shift</kbd> |
| Copy the link | <kbd>⌘ C</kbd> or <kbd>Ctrl C</kbd>, or click the address at the bottom |
| Close the picker | <kbd>Esc</kbd> |

Until you choose a key, the first nine apps use their place in the list, <kbd>1</kbd> to <kbd>9</kbd>.
Change the order and the keys in Preferences, or turn off an app you don't want in the picker:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/apps-dark.png">
  <img src="docs/images/apps-light.png" width="640" alt="The Apps tab, with Firefox, Google Chrome and its three profiles, and Safari. Each has a switch and a key, and one profile is turned off.">
</picture>

### Chrome profiles

Turn on **Chrome profiles** in Preferences, under General. Each profile then gets its own row, such as
"Chrome – Work", right after Google Chrome. You can give it a key, or turn it off, like any app.

It works with the regular Google Chrome, not yet with its Beta, Dev or Canary versions or with other
browsers. The profile names stay on your computer.

## Themes

Nine themes, light and dark. Browserood can follow your system or stay with the one you prefer.
Dracula is dark only.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/themes-dark.png">
  <img src="docs/images/themes-light.png" width="640" alt="The Themes tab, with nine themes and a preview of the picker">
</picture>

## Install

| Your computer | Download |
|---|---|
| **Mac** with Apple Silicon, macOS 15 or later | [Browserood-macOS.dmg](https://github.com/alexcalabrese/Browserood/releases/latest/download/Browserood-macOS.dmg) |
| **Windows** 10 or 11, x86-64 | [Browserood-Windows.zip](https://github.com/alexcalabrese/Browserood/releases/latest/download/Browserood-Windows.zip) |
| **Linux**, x86-64 | [Browserood-Linux.tar.gz](https://github.com/alexcalabrese/Browserood/releases/latest/download/Browserood-Linux.tar.gz) |

> [!IMPORTANT]
> Your Mac or PC will warn you the first time. Browserood isn't signed yet, because that needs a paid
> certificate. The steps below show how to allow it, once.

### macOS

1. Open the download and drag Browserood onto Applications.
2. Open Browserood from Applications. macOS says it can't check it: click **Done**.
3. Go to System Settings > Privacy & Security, scroll down to the message about Browserood, and click
   **Open Anyway**. Confirm, and enter your password if asked.
4. Say yes when Browserood asks to be your default browser.

For Preferences, click the drop icon in the menu bar.

<details>
<summary><b>Update, fix or remove it</b></summary>

- **Update:** Browserood looks for a new version once a day and asks before installing it. To look now,
  choose **Check for Updates...** in the menu bar.
- **Update from 0.1.0:** it can't update itself, so quit it from the menu bar and install the new download
  over it, once. macOS may ask you to allow it again.
- **The old icon is still there:** macOS keeps a copy. Run `touch /Applications/Browserood.app` in
  Terminal, or log out and back in.
- **Remove:** choose another browser in System Settings > Desktop & Dock, quit Browserood, and delete it
  from Applications.

</details>

### Windows

1. Right-click the download and choose **Extract All**. Put the `Browserood` folder where it can stay,
   then open `Browserood.exe` in it.
2. If Windows says it protected your PC, click **More info**, then **Run anyway**.
3. Choose Browserood as your default browser on the Settings page that opens.

For Preferences, right-click the drop icon in the tray.

<details>
<summary><b>Update, fix or remove it</b></summary>

- **Update:** Browserood looks for a new version once a day and asks before installing it. To look now,
  right-click the drop icon and choose **Check for Updates...**.
- **Update from 0.1.0:** it can't update itself, so quit it from the tray and replace the files in its
  folder with the new ones, once.
- **VCRUNTIME140.dll is missing:** install Microsoft's
  [Visual C++ Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).
- **Start with Windows:** turn it on in Preferences. Without it, a link still starts Browserood when
  needed.
- **Remove:** choose another default browser, quit Browserood from the tray, and delete its folder and its
  entries in the registry:

  ```bat
  reg delete HKCU\Software\Classes\BrowseroodURL /f
  reg delete HKCU\Software\Clients\StartMenuInternet\Browserood /f
  reg delete HKCU\Software\RegisteredApplications /v Browserood /f
  reg delete HKCU\Software\Microsoft\Windows\CurrentVersion\Run /v Browserood /f
  reg delete HKCU\Software\Browserood /f
  ```

</details>

### Linux

1. In the folder with the download, unpack it and start it:

   ```sh
   mkdir -p ~/.local/share
   tar -xzf Browserood-Linux.tar.gz -C ~/.local/share
   ~/.local/share/browserood-linux/browserood
   ```

2. In the window that opens, click the button that makes it your default browser.

It's built on Ubuntu 24.04, so an older system may not run it. It needs a Vulkan driver: if you have none,
install `mesa-vulkan-drivers`. For Preferences, start Browserood from your app launcher. There is no tray
icon yet.

<details>
<summary><b>Good to know, or remove it</b></summary>

- **Update:** Browserood looks for a new version once a day and tells you. Install it in Preferences. This
  needs libcurl and OpenSSL, which most systems have.
- **Update from 0.1.0:** it can't update itself, so quit it and unpack the new download over it, once.
- **Wayland:** the picker opens in the middle of the screen, because apps can't see where the pointer is.
- **Restore the last link, or quit:** right-click Browserood in the app launcher.
- **Start with your session:** turn it on in Preferences. Without it, a link still starts Browserood when
  needed.
- **Remove:** choose another default browser, quit Browserood, and delete
  `~/.local/share/browserood-linux`, `~/.local/share/applications/browserood.desktop`,
  `~/.local/share/icons/hicolor/scalable/apps/browserood.svg`,
  `~/.config/autostart/browserood.desktop` and `~/.config/browserood`.

</details>

## Develop

Browserood is written in [Blood](https://github.com/anomalyco/blood). Install the version pinned in
[package.blood](package.blood). On macOS and Linux:

```sh
curl -fsSL https://raw.githubusercontent.com/anomalyco/blood/v0.0.25/tools/install/install.sh | sh -s -- --version 0.0.25
export PATH="$HOME/.blood/bin:$PATH"   # add this line to ~/.zshrc or ~/.bashrc to keep it
```

Then, in this project's folder:

```sh
blood check                        # types and ownership
blood lint
blood test                         # opens no window
blood run -- https://example.com   # shows the picker once
```

`check` and `lint` need only Blood. The rest also needs a recent C compiler:

| Platform | Needs |
|---|---|
| macOS 15+, Apple Silicon | Xcode or Command Line Tools 16.3+. Older ones fail on `-std=c23` and `#embed`. |
| Linux | Clang 19+. On Ubuntu 24.04, `tools/setup-ubuntu.sh` installs everything. To open a window: a Vulkan driver, `wgpu-native` v29, and the development packages for Wayland, XCB, xkbcommon, FreeType, HarfBuzz and Fontconfig. |
| Windows 10/11, x86-64 | Clang and `lld-link`, plus Visual Studio Build Tools with the C++ workload and a Windows SDK. Blood calls this target experimental. |

To use another compiler, set `BLOOD_CC` to its path.

To build what people download:

| System | Command | Result |
|---|---|---|
| macOS | `tools/dmg-mac.sh` | `dist/Browserood-macOS.dmg`, and the app itself in `dist` |
| Windows | `tools/bundle-windows.ps1` | `dist/Browserood-Windows.zip`, and the program itself in `dist/Browserood` |
| Linux | `tools/bundle-linux.sh` | `dist/browserood-linux.tar.gz` |

To release a version, raise it in `package.blood` and `src/prefs.blood`, start CI by hand, and run
`tools/release.sh` once it passes. That makes a draft on GitHub, which you publish there. Publishing it
offers the update to everyone who has the app.

The release script signs the update with a key in your Keychain. Before the first one, run
`tools/update-key.sh`, commit `native/update_key.h`, and keep a backup of the key offline: without it,
nobody who has the app can get another update.

- [docs/spec.md](docs/spec.md): how Browserood should behave, and how it works on each system.
- [design/brilliant](design/brilliant): the design, made in [Brilliant](https://brilliant.design).
- [site](site): the website.

## Thanks and licence

Browserood is inspired by [Browserosaurus](https://github.com/will-stone/browserosaurus) by Will Stone,
and follows its behaviour. The app list and the rules for Discord, Teams and Pocket links come from it,
changed for Browserood. It's a separate project and isn't affiliated with it.

It's written in [Blood](https://blood-lang.org), but isn't an official Blood project or affiliated with it.

Licensed under [GPL-3.0-only](LICENSE), the same as Browserosaurus.
