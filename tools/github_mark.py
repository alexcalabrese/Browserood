#!/usr/bin/env python3
"""Cuts the GitHub logo in site/src/lib/icons.ts into the triangles of src/github_mark.blood,
because `ui` can only fill triangles:

    python3 tools/github_mark.py
"""
import pathlib, re

ROOT = pathlib.Path(__file__).resolve().parent.parent
# Straight pieces in each curve. `ui` draws 128 triangles at most in one picture.
STEPS = 3


def outline(path):
    """The points along `path`, which is one closed shape."""
    out, at, last, i = [], (0.0, 0.0), (0.0, 0.0), 0
    parts = re.findall(r"[A-Za-z]|-?(?:\d+\.\d*|\.\d+|\d+)", path)
    command = ""

    def number():
        nonlocal i
        i += 1
        return float(parts[i - 1])

    while i < len(parts):
        if parts[i].isalpha():
            command = parts[i]
            i += 1
        base = at if command.islower() else (0.0, 0.0)
        point = lambda: (base[0] + number(), base[1] + number())
        kind = command.lower()
        if kind == "m":
            at = last = point()
            out.append(at)
            command = "l" if command == "m" else "L"
        elif kind in "cs":
            first = point() if kind == "c" else (2 * at[0] - last[0], 2 * at[1] - last[1])
            second, end = point(), point()
            for n in range(1, STEPS + 1):
                t = n / STEPS
                u = 1 - t
                out.append(tuple(u**3 * at[k] + 3 * u * u * t * first[k] + 3 * u * t * t * second[k] + t**3 * end[k] for k in (0, 1)))
            at, last = end, second
        else:
            raise SystemExit(f"{command} isn't supported")
    clean = []
    for p in out:
        if not clean or abs(p[0] - clean[-1][0]) + abs(p[1] - clean[-1][1]) > 0.02:
            clean.append(p)
    if abs(clean[0][0] - clean[-1][0]) + abs(clean[0][1] - clean[-1][1]) < 0.1:
        clean.pop()
    return clean


def cross(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def area(points):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(points, points[1:] + points[:1])) / 2


def triangles(points):
    """Cuts off one corner at a time."""
    left, out = list(range(len(points))), []
    while len(left) > 3:
        for n in range(len(left)):
            a, b, c = left[n - 1], left[n], left[(n + 1) % len(left)]
            corner = [points[k] for k in (a, b, c)]
            inside = lambda p: all(cross(corner[k], corner[(k + 1) % 3], p) >= 0 for k in range(3))
            if cross(*corner) > 0 and not any(inside(points[k]) for k in left if k not in (a, b, c)):
                out.append((a, b, c))
                left.pop(n)
                break
        else:
            raise SystemExit("the outline crosses itself")
    return out + [tuple(left)]


icons = (ROOT / "site/src/lib/icons.ts").read_text()
points = outline(re.search(r'github: \{ box: "0 0 24 24", path: "([^"]+)"', icons).group(1))
if area(points) < 0:
    points.reverse()
cut = triangles(points)
assert len(cut) <= 128, len(cut)
assert abs(sum(area([points[k] for k in t]) for t in cut) - area(points)) < 0.001

rows = lambda items, n: "\n".join("    " + ", ".join(items[i : i + n]) for i in range(0, len(items), n))
(ROOT / "src/github_mark.blood").write_text(
    f"""/// The GitHub logo, for the links that go there. Written by tools/github_mark.py: don't change it here.
namespace github_mark

/// Its outline, on a grid of 24 by 24.
pub const POINTS: [(f32, f32); {len(points)}] = [
{rows([f"({x:.3f}, {y:.3f})" for x, y in points], 8)}
]

/// The triangles that fill it, by the places of their corners in `POINTS`.
pub const TRIANGLES: [(u8, u8, u8); {len(cut)}] = [
{rows([f"({a}, {b}, {c})" for a, b, c in cut], 10)}
]
"""
)
print(len(points), "points,", len(cut), "triangles")
