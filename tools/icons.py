#!/usr/bin/env python3
"""Draws the logo into every icon file the app uses. Run it on macOS after changing the logo:

    python3 tools/icons.py

It writes icons/ and native/win_icon.c. The same outline is in design/brilliant (Logo),
src/logo.blood (About tab), src/linux.blood (SVG) and native/mac.m (menu bar): change them too.
"""
import math, pathlib, struct, subprocess, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
# On a grid of 100 by 100.
DROP = "M46.6 6.6Q50 2.8 53.4 6.6C62 16.4 84 39 84 61A34 34 0 0 1 16 61C16 39 38 16.4 46.6 6.6Z"
# A drop this many pixels high or less gets the solid globe: thin lines would blur.
SMALL = 28
# This high or less there is room for two lines only.
TINY = 17


def middle(at, start, pixel):
    """The middle of the pixel that holds `at`, so a line there stays sharp."""
    return start + (math.ceil((at - start) / pixel - 0.01) - 0.5) * pixel


def globe(px, pixel, left, top):
    """The globe in the drop: white lines, or a white disc with the lines cut out of it. A pixel is
    `pixel` wide on the grid, and the picture's corner is at (left, top)."""
    if px <= TINY:
        return (
            '<circle cx="50" cy="61" r="27.5" fill="#FFFFFF"/>'
            f'<path d="M{middle(50, left, pixel):.2f} 32V90M21 {middle(61, top, pixel):.2f}H79" stroke="url(#d)" stroke-width="{pixel:.2f}"/>'
        )
    if px <= SMALL:
        return (
            '<circle cx="50" cy="61" r="27.5" fill="#FFFFFF"/><g fill="none" stroke="url(#d)" stroke-width="5">'
            '<ellipse cx="50" cy="61" rx="11" ry="31"/><path d="M21 61H79"/></g>'
        )
    return (
        '<g fill="none" stroke="#FFFFFF" stroke-width="5"><circle cx="50" cy="61" r="25"/>'
        '<ellipse cx="50" cy="61" rx="10.5" ry="25"/><path d="M25 61H75"/></g>'
    )


def mark(px, top, bottom, *grid):
    """The drop's colours and shapes, for a drop `px` pixels high. `grid` is as in globe()."""
    return (
        f'<defs><linearGradient id="d" x1="50" y1="4" x2="50" y2="95" gradientUnits="userSpaceOnUse">'
        f'<stop offset="0" stop-color="{top}"/><stop offset="1" stop-color="{bottom}"/></linearGradient></defs>',
        f'<path d="{DROP}" fill="url(#d)"/>{globe(px, *grid)}',
    )


def drop(px):
    """The drop alone, for Windows and Linux. It fills the height."""
    defs, body = mark(px, "#EC4C62", "#E0405A", 94 / px, 3, 2.5)
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{px}" height="{px}" viewBox="3 2.5 94 94">{defs}{body}</svg>\n'


def tile(px):
    """The drop on its dark tile, for macOS, with the margin Apple's icons have."""
    # Apple's tile is 824 of 1024. Tiny pictures can't spare that much.
    tiny = px <= 32
    side = 88 if tiny else 80.47
    at, k = (100 - side) / 2, side * (0.88 if tiny else 0.8) / 100
    defs, body = mark(px * k, "#F4566B", "#D93049", 100 / px / k, 50 - 50 / k, 50 - 50 / k)
    line = max(100 / px, 0.75)
    ground = (
        '<linearGradient id="t" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#2A2342"/>'
        '<stop offset="1" stop-color="#0C0A12"/></linearGradient>'
    )
    box = f'x="{at + line / 2:.2f}" y="{at + line / 2:.2f}" width="{side - line:.2f}" height="{side - line:.2f}" rx="{side * 0.225:.2f}"'
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{px}" height="{px}" viewBox="0 0 100 100">'
        f'{defs.replace("</defs>", ground + "</defs>")}<rect {box} fill="url(#t)" stroke="#544B78" stroke-width="{line:.2f}"/>'
        f'<g transform="translate({50 - 50 * k:.2f} {50 - 50 * k:.2f}) scale({k:.4f})">{body}</g></svg>\n'
    )


def png(svg, px, out, work):
    """Draws `svg` with macOS itself, `px` pixels wide and high."""
    source = work / "one.svg"
    source.write_text(svg)
    script = f"""ObjC.import('AppKit');
const image = $.NSImage.alloc.initWithContentsOfFile('{source}');
const rep = $.NSBitmapImageRep.alloc.initWithBitmapDataPlanesPixelsWidePixelsHighBitsPerSampleSamplesPerPixelHasAlphaIsPlanarColorSpaceNameBytesPerRowBitsPerPixel(null, {px}, {px}, 8, 4, true, false, $.NSDeviceRGBColorSpace, 0, 0);
$.NSGraphicsContext.setCurrentContext($.NSGraphicsContext.graphicsContextWithBitmapImageRep(rep));
image.drawInRect($.NSMakeRect(0, 0, {px}, {px}));
rep.representationUsingTypeProperties($.NSBitmapImageFileTypePNG, $({{}})).writeToFileAtomically('{out}', true);"""
    subprocess.run(["osascript", "-l", "JavaScript", "-e", script], check=True, stdout=subprocess.DEVNULL)


def ico(pictures):
    """A Windows .ico file: a list of pictures, then their bytes."""
    listing, body = struct.pack("<HHH", 0, 1, len(pictures)), b""
    start = len(listing) + 16 * len(pictures)
    for px, data in pictures:
        listing += struct.pack("<BBBBHHII", px % 256, px % 256, 0, 0, 1, 32, len(data), start + len(body))
        body += data
    return listing + body


def source(data):
    """The .ico file as C, for the tray and the windows."""
    rows = ["    " + ",".join(str(b) for b in data[i : i + 32]) + "," for i in range(0, len(data), 32)]
    head = [
        "// icons/browserood.ico, for the tray and the windows. Written by tools/icons.py.",
        "#include <stddef.h>",
        "extern const unsigned char browserood_ico[];",
        "extern const size_t browserood_ico_size;",
        "const unsigned char browserood_ico[] = {",
    ]
    return "\n".join(head + rows + ["};", "const size_t browserood_ico_size = sizeof browserood_ico;"]) + "\n"


def main():
    icons = ROOT / "icons"
    icons.mkdir(exist_ok=True)
    (icons / "macos.svg").write_text(tile(1024))
    (icons / "drop.svg").write_text(drop(128))
    with tempfile.TemporaryDirectory() as t:
        work = pathlib.Path(t)
        parts = work / "browserood.iconset"
        parts.mkdir()
        for pt in (16, 32, 128, 256, 512):
            png(tile(pt), pt, parts / f"icon_{pt}x{pt}.png", work)
            png(tile(pt * 2), pt * 2, parts / f"icon_{pt}x{pt}@2x.png", work)
        subprocess.run(["iconutil", "-c", "icns", parts, "-o", icons / "browserood.icns"], check=True)
        pictures = []
        for px in (16, 20, 24, 32, 40, 48, 64, 256):
            png(drop(px), px, work / "w.png", work)
            pictures.append((px, (work / "w.png").read_bytes()))
    (icons / "browserood.ico").write_bytes(ico(pictures))
    (ROOT / "native/win_icon.c").write_text(source(ico(pictures)))


main()
