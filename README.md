# Browserood

A browser prompter for macOS, Windows and Linux, written in
[Blood](https://github.com/anomalyco/blood) and inspired by
[Browserosaurus](https://github.com/will-stone/browserosaurus).

Set it as your default browser. When you click a link in another app, a small picker
appears and you choose which browser opens it.

![The picker, with Firefox selected](docs/evidence/pr-4/selected.png)

> **Status: early.** It works on macOS, Windows and Linux, and stays in the background. On
> macOS and Windows it has an icon in the menu bar or the tray; on Linux not yet.
> [docs/spec.md](docs/spec.md) has the target behaviour and the build order.

## Use it on macOS

```sh
tools/bundle-mac.sh
cp -R dist/Browserood.app /Applications/
open /Applications/Browserood.app
```

The first launch asks to make it your default browser. You can also do that later: click the
drop icon in the menu bar and choose Preferences... The order of the apps and their hotkeys are
there too, and a switch to start Browserood when you log in. Until you choose a hotkey, an app has
the number of its place in the list, 1 to 9. To go back, choose another browser in System Settings >
Desktop & Dock.

## Use it on Windows

Download `browserood-windows` from the latest CI run, or build it with
`blood build browserood.main -o browserood.exe` and give the file its icon with
`tools/icon-windows.ps1 browserood.exe`. Put `browserood.exe` where it can stay, then start it. It
isn't signed, so Windows may warn about it. If it says VCRUNTIME140.dll is missing, install
Microsoft's Visual C++ Redistributable.

The first launch opens the page in Settings where you can choose it as your default browser. After
that, right-click the drop icon in the tray for its preferences, or start it again. It starts
with Windows only if you turn that on there, but a link starts it when needed.

To remove it, choose another default browser, quit it from the tray, and delete the file and its
entries in the registry:

```bat
reg delete HKCU\Software\Classes\BrowseroodURL /f
reg delete HKCU\Software\Clients\StartMenuInternet\Browserood /f
reg delete HKCU\Software\RegisteredApplications /v Browserood /f
reg delete HKCU\Software\Microsoft\Windows\CurrentVersion\Run /v Browserood /f
```

## Use it on Linux

Download `browserood-linux` from the latest CI run, or build it with `tools/bundle-linux.sh`. It's
built for x86-64 on Ubuntu 24.04, and an older system may not run it. It needs a Vulkan driver; if you
have none, install `mesa-vulkan-drivers`.

```sh
tar -xzf browserood-linux.tar.gz -C ~/.local/share
~/.local/share/browserood-linux/browserood
```

That opens the preferences, where a button makes it your default browser. It also adds Browserood to
your app launcher: start it there for the preferences, or right-click it to restore the last link or
to quit. It starts with your session only if you turn that on in the preferences, but a
link starts it when needed.

On Wayland the picker opens in the middle of the screen, because apps can't see where the pointer is.

To remove it, choose another default browser, quit Browserood, and delete
`~/.local/share/browserood-linux`, `~/.local/share/applications/browserood.desktop`,
`~/.config/autostart/browserood.desktop` and `~/.config/browserood`.

## Develop

Install the Blood version pinned in [package.blood](package.blood), then:

```sh
blood check   # types and ownership
blood lint
blood test    # headless, opens no window
blood run -- https://example.com   # shows the picker once
```

`check` and `lint` need only Blood. `test`, `run` and `build` also compile the native half of
Blood's `ui` package, which needs a recent C compiler:

| Platform | Needs |
|---|---|
| macOS 15+ (Apple Silicon) | Xcode or Command Line Tools 16.3+. Older ones fail on `-std=c23` and `#embed`. |
| Linux | Clang 19+. On Ubuntu 24.04, `tools/setup-ubuntu.sh` installs everything. To open a window: a Vulkan driver, `wgpu-native` v29, and the development packages for Wayland, XCB, xkbcommon, FreeType, HarfBuzz and Fontconfig. |
| Windows 10/11 x86-64 | Clang and `lld-link`, plus Visual Studio Build Tools with the C++ workload and a Windows SDK. Blood calls this target experimental. |

To use a compiler other than the default, set `BLOOD_CC` to its path.

## Licence

[GPL-3.0-only](LICENSE), the same as Browserosaurus, whose behaviour and app list this project
follows. Browserosaurus is copyright Will Stone. Browserood is a separate project and isn't
affiliated with it.
