#!/usr/bin/env python3
"""Screenshot checks and conversion for the player's QUAT_SCREENSHOT output.

  capture.py check IN.ppm [--min-luma X] [--max-luma X] [--dark]
  capture.py png IN.ppm OUT.png [--downscale N]
  capture.py luma IN.ppm

check fails (exit 1) on a frame that is not a real render: too few colours
(blank or uniform), a large exact-black rectangle (a NaN or Inf in the HDR
chain renders as exact black), or a mean luma outside the given range.
--dark is for a night frame before the engine draws a night sky (quat-3d
R22.2): near-black and nearly uniform is legitimate there, so it requires
fewer colours and checks the share of exact-black pixels instead of the
largest black rectangle. A real lavapipe night frame has about 10% exact
black and 57 colours; a frame that NaN'd or was cleared but never drawn is
almost all exact black. Re-baseline when R22.2 lands.
Exit 2: unreadable input. Standard library only.
"""

import argparse
import struct
import sys
import zlib

MIN_COLOURS = 64
MIN_COLOURS_DARK = 16
MAX_EXACT_BLACK_SHARE_DARK = 0.5
MAX_BLACK_SHARE = 0.01
MIN_BLACK_SIDE = 16
MAX_PIXELS = 8192 * 8192


def read_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    fields = []
    pos = 0
    while len(fields) < 4:
        while pos < len(data) and data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            while pos < len(data) and data[pos:pos + 1] != b"\n":
                pos += 1
            continue
        start = pos
        while pos < len(data) and not data[pos:pos + 1].isspace():
            pos += 1
        if start == pos:
            raise ValueError("truncated header")
        fields.append(data[start:pos])
    pos += 1
    if fields[0] != b"P6" or fields[3] != b"255":
        raise ValueError("not an 8-bit binary PPM")
    width, height = int(fields[1]), int(fields[2])
    if width <= 0 or height <= 0 or width * height > MAX_PIXELS:
        raise ValueError(f"bad size {width}x{height}")
    pixels = data[pos:pos + width * height * 3]
    if len(pixels) != width * height * 3:
        raise ValueError("truncated pixel data")
    return width, height, pixels


def largest_black_rect(width, height, px):
    """Largest area of an axis-aligned exact-black rectangle (histogram stack)."""
    heights = [0] * width
    best = 0
    for y in range(height):
        row = px[y * width * 3:(y + 1) * width * 3]
        for x in range(width):
            if row[3 * x] == 0 and row[3 * x + 1] == 0 and row[3 * x + 2] == 0:
                heights[x] += 1
            else:
                heights[x] = 0
        stack = []
        for x in range(width + 1):
            h = heights[x] if x < width else 0
            start = x
            while stack and stack[-1][1] >= h:
                start, top = stack.pop()
                w = x - start
                if top >= MIN_BLACK_SIDE and w >= MIN_BLACK_SIDE:
                    best = max(best, top * w)
            stack.append((start, h))
    return best


def mean_luma(px):
    n = len(px) // 3
    total = sum(px[0::3]) * 0.2126 + sum(px[1::3]) * 0.7152 + sum(px[2::3]) * 0.0722
    return total / n / 255.0


def check(args):
    width, height, px = read_ppm(args.input)
    luma = mean_luma(px)
    if args.dark:
        pixels = width * height
        colours = len({px[i:i + 3] for i in range(0, len(px), 3)})
        black = sum(1 for i in range(0, len(px), 3) if px[i:i + 3] == b"\x00\x00\x00")
        if colours < MIN_COLOURS_DARK:
            return f"only {colours} colours: blank frame, not a night render"
        if black > MAX_EXACT_BLACK_SHARE_DARK * pixels:
            return f"{black / pixels:.0%} exact-black pixels (NaN/Inf, or never drawn?)"
        if args.min_luma is not None and luma < args.min_luma:
            return f"mean luma {luma:.4f} below {args.min_luma} for a night frame"
        if args.max_luma is not None and luma > args.max_luma:
            return f"mean luma {luma:.3f} above {args.max_luma} for a night frame"
        print(f"capture: {args.input}: ok, dark ({width}x{height}, {colours} colours, "
              f"{black / pixels:.1%} exact black, luma {luma:.4f})")
        return None
    colours = len({px[i:i + 3] for i in range(0, len(px), 3 * 7)})
    if colours < MIN_COLOURS:
        return f"only {colours} colours: blank or uniform frame"
    black = largest_black_rect(width, height, px)
    if black > MAX_BLACK_SHARE * width * height:
        return f"exact-black rectangle of {black} px (NaN/Inf in the HDR chain?)"
    if args.min_luma is not None and luma < args.min_luma:
        return f"mean luma {luma:.3f} below {args.min_luma}"
    if args.max_luma is not None and luma > args.max_luma:
        return f"mean luma {luma:.3f} above {args.max_luma}"
    print(f"capture: {args.input}: ok ({width}x{height}, {colours}+ colours, luma {luma:.3f})")
    return None


def to_png(args):
    width, height, px = read_ppm(args.input)
    n = max(1, args.downscale)
    out_w, out_h = width // n, height // n
    rows = []
    for y in range(out_h):
        src = px[(y * n) * width * 3:(y * n + 1) * width * 3]
        line = bytearray(b"\x00")
        for x in range(out_w):
            line += src[x * n * 3:x * n * 3 + 3]
        rows.append(bytes(line))

    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body +
                struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    png = (b"\x89PNG\r\n\x1a\n" +
           chunk(b"IHDR", struct.pack(">IIBBBBB", out_w, out_h, 8, 2, 0, 0, 0)) +
           chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))
    with open(args.output, "wb") as f:
        f.write(png)
    return None


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("input")
    c.add_argument("--min-luma", type=float)
    c.add_argument("--max-luma", type=float)
    c.add_argument("--dark", action="store_true")
    p = sub.add_parser("png")
    p.add_argument("input")
    p.add_argument("output")
    p.add_argument("--downscale", type=int, default=1)
    lu = sub.add_parser("luma")
    lu.add_argument("input")
    args = parser.parse_args()
    try:
        if args.cmd == "check":
            problem = check(args)
        elif args.cmd == "png":
            problem = to_png(args)
        else:
            print(f"{mean_luma(read_ppm(args.input)[2]):.4f}")
            problem = None
    except (OSError, ValueError) as e:
        print(f"capture: {args.input}: unreadable: {e}", file=sys.stderr)
        return 2
    if problem:
        print(f"capture: {args.input}: {problem}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
