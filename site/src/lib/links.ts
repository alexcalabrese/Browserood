export const repo = "https://github.com/alexcalabrese/Browserood";

const file = (name: string) => `${repo}/releases/latest/download/${name}`;

export const links = {
  author: "https://alexcalabrese.com",
  issues: `${repo}/issues`,
  licence: `${repo}/blob/main/LICENSE`,
  install: `${repo}#install`,
  blood: "https://blood-lang.org",
};

export const downloads = [
  {
    id: "mac",
    name: "Mac",
    needs: "Apple Silicon, macOS 15 or later",
    size: "1.8 MB",
    kind: ".dmg",
    icon: "apple",
    href: file("Browserood-macOS.dmg"),
  },
  {
    id: "windows",
    name: "Windows",
    needs: "Windows 10 or 11, x86-64",
    size: "1.2 MB",
    kind: ".zip",
    icon: "windows",
    href: file("Browserood-Windows.zip"),
  },
  {
    id: "linux",
    name: "Linux",
    needs: "x86-64, made on Ubuntu 24.04",
    size: "4.4 MB",
    kind: ".tar.gz",
    icon: "linux",
    href: file("Browserood-Linux.tar.gz"),
  },
] as const;
