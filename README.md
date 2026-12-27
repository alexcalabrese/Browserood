# Browserood

A browser prompter for macOS, Windows and Linux, written in
[Blood](https://github.com/anomalyco/blood) and inspired by
[Browserosaurus](https://github.com/will-stone/browserosaurus).

Set it as your default browser. When you click a link in another app, a small picker
appears and you choose which browser opens it.

> **Status: early.** On macOS, `blood run -- https://example.com` shows the picker with your
> installed apps and opens the link in the one you choose. It can't be the default browser yet, and
> Windows and Linux don't find or open apps yet. [docs/spec.md](docs/spec.md) has the target
> behaviour and the build order.

## Develop

Install the Blood version pinned in [package.blood](package.blood), then:

```sh
blood check   # types and ownership
blood lint
blood test    # headless, opens no window
blood run -- https://example.com
```

`check` and `lint` need only Blood. `test`, `run` and `build` also compile the native half of
Blood's `ui` package, which needs a recent C compiler:

| Platform | Needs |
|---|---|
| macOS 15+ (Apple Silicon) | Xcode or Command Line Tools 16.3+. Older ones fail on `-std=c23` and `#embed`. |
| Linux | Clang 19+. To open a window: a Vulkan driver, `wgpu-native` v29, and the development packages for Wayland, XCB, xkbcommon, FreeType, HarfBuzz and Fontconfig. |
| Windows 10/11 x86-64 | Clang and `lld-link`, plus Visual Studio Build Tools with the C++ workload and a Windows SDK. Blood calls this target experimental. |

To use a compiler other than the default, set `BLOOD_CC` to its path.

## Licence

[GPL-3.0-only](LICENSE), the same as Browserosaurus, whose behaviour and app list this project
follows. Browserosaurus is copyright Will Stone. Browserood is a separate project and isn't
affiliated with it.
