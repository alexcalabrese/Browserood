<div align="center">

<img src="icons/macos.svg" width="128" alt="">

# Browserood

### The browser picker that's there before you blink

**Ready in about 8 ms · Under 3 MB**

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
- **Tiny:** the whole Mac app is under 3 MB, smaller than many photos.
- **Easy:** one click or one key, and it opens right where your pointer is.
- **Yours:** put your apps in any order, give each its own key, and choose from nine themes.
- **Quiet:** it waits in the background, and makes no network requests of its own.

> [!NOTE]
> Browserood is young. It works on all three systems, but there is no installer or automatic update yet.

## Small and fast

| About 8 ms | 2.9 MB |
|:---:|:---:|
| from your link arriving to the picker being drawn | for the whole Mac app |

Browserood is a native program, with no web browser packed inside. It waits in the background and
remembers your apps, so a link has nothing to wait for.

<sub>Measured on a MacBook Pro with M4 Pro and macOS 15.8.5, with Browserood already running: a median of
6 to 8 ms and at most about 10 ms, over two runs of 33 links. The app you click in and your display add
a little of their own. The Windows program is 2.3 MB, and the Linux download is 4.4 MB because it brings
a graphics library. [All the numbers](docs/evidence/pr-24/speed.txt).</sub>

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
Change the order and the keys in Preferences:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/apps-dark.png">
  <img src="docs/images/apps-light.png" width="640" alt="The Apps tab, with five browsers in order and a key for each">
</picture>

## Themes

Nine themes, light and dark. Browserood can follow your system or stay with the one you prefer.
Dracula is dark only.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/themes-dark.png">
  <img src="docs/images/themes-light.png" width="640" alt="The Themes tab, with nine themes and a preview of the picker">
</picture>

## Install

### macOS

You need macOS 15 or later on Apple Silicon, and Xcode or its Command Line Tools, 16.3 or later.

1. Install [Blood](https://github.com/anomalyco/blood), the language Browserood is written in:

   ```sh
   curl -fsSL https://raw.githubusercontent.com/anomalyco/blood/v0.0.25/tools/install/install.sh | sh -s -- --version 0.0.25
   export PATH="$HOME/.blood/bin:$PATH"
   ```

2. In this project's folder, build the app, install it and open it:

   ```sh
   tools/bundle-mac.sh &&
     cp -R dist/Browserood.app /Applications/ &&
     touch /Applications/Browserood.app &&
     open /Applications/Browserood.app
   ```

3. Say yes when it asks to be your default browser.

For Preferences, click the drop icon in the menu bar.

<details>
<summary><b>Update, fix or remove it</b></summary>

- **Update:** quit Browserood from the menu bar, then repeat step 2.
- **`blood: command not found`:** your terminal doesn't know where Blood is. Add it for good with
  `echo 'export PATH="$HOME/.blood/bin:$PATH"' >> ~/.zshrc`, then open a new terminal.
- **The old icon is still there:** macOS keeps a copy. `touch /Applications/Browserood.app` refreshes
  it. If that isn't enough, log out and back in.
- **Remove:** choose another browser in System Settings > Desktop & Dock, quit Browserood, and delete it
  from Applications.

</details>

### Windows

You need Windows 10 or 11 on x86-64.

1. Download `browserood-windows` from the latest successful
   [CI run](https://github.com/alexcalabrese/Browserood/actions/workflows/ci.yml).
2. Put `browserood.exe` where it can stay, then start it. It isn't signed, so Windows may warn about it.
3. Choose Browserood as your default browser on the Settings page that opens.

For Preferences, right-click the drop icon in the tray.

<details>
<summary><b>Build, fix or remove it</b></summary>

- **Build it yourself:** run `blood build browserood.main -o browserood.exe`, then
  `tools/icon-windows.ps1 browserood.exe` to give the file its icon.
- **VCRUNTIME140.dll is missing:** install Microsoft's Visual C++ Redistributable.
- **Start with Windows:** turn it on in Preferences. Without it, a link still starts Browserood when
  needed.
- **Remove:** choose another default browser, quit Browserood from the tray, and delete the file and its
  entries in the registry:

  ```bat
  reg delete HKCU\Software\Classes\BrowseroodURL /f
  reg delete HKCU\Software\Clients\StartMenuInternet\Browserood /f
  reg delete HKCU\Software\RegisteredApplications /v Browserood /f
  reg delete HKCU\Software\Microsoft\Windows\CurrentVersion\Run /v Browserood /f
  ```

</details>

### Linux

It's built for x86-64 on Ubuntu 24.04, so an older system may not run it. You also need a Vulkan driver:
if you have none, install `mesa-vulkan-drivers`.

1. Download `browserood-linux` from the latest successful
   [CI run](https://github.com/alexcalabrese/Browserood/actions/workflows/ci.yml).
2. Unpack it and start it:

   ```sh
   tar -xzf browserood-linux.tar.gz -C ~/.local/share
   ~/.local/share/browserood-linux/browserood
   ```

3. In the window that opens, click the button that makes it your default browser.

For Preferences, start Browserood from your app launcher. There is no tray icon yet.

<details>
<summary><b>Good to know, build or remove it</b></summary>

- **Wayland:** the picker opens in the middle of the screen, because apps can't see where the pointer is.
- **Restore the last link, or quit:** right-click Browserood in the app launcher.
- **Start with your session:** turn it on in Preferences. Without it, a link still starts Browserood when
  needed.
- **Build it yourself:** run `tools/bundle-linux.sh`.
- **Remove:** choose another default browser, quit Browserood, and delete
  `~/.local/share/browserood-linux`, `~/.local/share/applications/browserood.desktop`,
  `~/.local/share/icons/hicolor/scalable/apps/browserood.svg`,
  `~/.config/autostart/browserood.desktop` and `~/.config/browserood`.

</details>

## Develop

Install the Blood version pinned in [package.blood](package.blood), then:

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

- [docs/spec.md](docs/spec.md): how Browserood should behave, and how it works on each system.
- [design/brilliant](design/brilliant): the design, made in [Brilliant](https://brilliant.design).

## Thanks and licence

Browserood is inspired by [Browserosaurus](https://github.com/will-stone/browserosaurus) by Will Stone,
and follows its behaviour and app list. It's a separate project and isn't affiliated with it.

Licensed under [GPL-3.0-only](LICENSE), the same as Browserosaurus.
