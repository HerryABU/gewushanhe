"""Pixel statistics for a UE screenshot.

The point is to answer "what does the frame actually contain" without looking
at it: a ground-level view must show ground tones in the lower bands and sky in
the upper ones. Reading numbers beats guessing from a window nobody can inspect.

Usage: python tools/scripts/probe-screenshot.py <shot.png> [<shot2.png> ...]
"""

import struct
import sys
import zlib

import numpy as np

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def read_png(path):
    """Decode an 8-bit non-interlaced PNG into an (h, w, channels) array."""
    blob = open(path, "rb").read()
    if blob[:8] != PNG_SIGNATURE:
        raise ValueError("%s is not a PNG" % path)
    pos = 8
    idat = b""
    width = height = bit_depth = color_type = None
    while pos < len(blob):
        length = struct.unpack(">I", blob[pos:pos + 4])[0]
        kind = blob[pos + 4:pos + 8]
        chunk = blob[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, bit_depth, color_type, _comp, _filt, interlace = struct.unpack(
                ">IIBBBBB", chunk)
            if interlace:
                raise ValueError("interlaced PNG not supported")
            if bit_depth != 8:
                raise ValueError("only 8-bit PNG supported (got %d)" % bit_depth)
        elif kind == b"IDAT":
            idat += chunk
        elif kind == b"IEND":
            break
    channels = CHANNELS[color_type]
    raw = zlib.decompress(idat)
    stride = width * channels
    out = np.zeros((height, stride), dtype=np.uint8)
    prev = np.zeros(stride, dtype=np.uint8)
    cursor = 0
    for y in range(height):
        method = raw[cursor]
        cursor += 1
        line = np.frombuffer(raw[cursor:cursor + stride], dtype=np.uint8).copy()
        cursor += stride
        if method == 0:
            pass
        elif method == 1:  # Sub: running sum per channel along the row
            line = (np.cumsum(line.reshape(width, channels), axis=0) & 0xFF).reshape(-1)
        elif method == 2:  # Up
            line = (line.astype(np.int16) + prev.astype(np.int16)).astype(np.uint8)
        elif method == 3:  # Average
            for i in range(stride):
                left = int(line[i - channels]) if i >= channels else 0
                line[i] = (int(line[i]) + (left + int(prev[i])) // 2) & 0xFF
        elif method == 4:  # Paeth
            for i in range(stride):
                left = int(line[i - channels]) if i >= channels else 0
                up = int(prev[i])
                upleft = int(prev[i - channels]) if i >= channels else 0
                estimate = left + up - upleft
                da, db, dc = abs(estimate - left), abs(estimate - up), abs(estimate - upleft)
                if da <= db and da <= dc:
                    predictor = left
                elif db <= dc:
                    predictor = up
                else:
                    predictor = upleft
                line[i] = (int(line[i]) + predictor) & 0xFF
        out[y] = line
        prev = line
    return out.reshape(height, width, channels)


def band_stats(pixels, name):
    """Average colour per horizontal band (top -> bottom) plus band verdicts."""
    height, width, channels = pixels.shape
    rgb = pixels[:, :, :3].astype(np.float32)
    if channels == 4:
        alpha = pixels[:, :, 3:4].astype(np.float32) / 255.0
        rgb = rgb * alpha  # premultiply so a transparent overlay reads as black
    print("%s  %dx%d ch=%d  mean=(%.0f, %.0f, %.0f)" % (
        name, width, height, channels,
        rgb[:, :, 0].mean(), rgb[:, :, 1].mean(), rgb[:, :, 2].mean()))
    bands = []
    for index in range(10):
        top = int(height * index / 10)
        bottom = int(height * (index + 1) / 10)
        if bottom <= top:
            continue
        strip = rgb[top:bottom]
        colour = (strip[:, :, 0].mean(), strip[:, :, 1].mean(), strip[:, :, 2].mean())
        bands.append(colour)
        label = "TOP " if index < 2 else ("MID " if index < 8 else "BOTTOM")
        # Sky blue is dominated by blue; ground grey by all channels being close.
        spread = max(colour) - min(colour)
        tone = "sky" if (colour[2] > colour[0] + 12 and spread > 15) else (
            "grey" if spread <= 15 else "mixed")
        print("  %-6s band %d (%3d-%3d%%): rgb=(%5.0f,%5.0f,%5.0f)  %s" % (
            label, index + 1, index * 10, (index + 1) * 10, colour[0], colour[1], colour[2], tone))
    if len(bands) >= 2:
        print("  top-band rgb=(%.0f,%.0f,%.0f)  bottom-band rgb=(%.0f,%.0f,%.0f)" % (
            bands[0][0], bands[0][1], bands[0][2],
            bands[-1][0], bands[-1][1], bands[-1][2]))
    # Fraction of pixels that look like the unlit sky dome (0.16, 0.42, 0.78).
    blue_dominant = (rgb[:, :, 2] > rgb[:, :, 0] + 12) & (rgb[:, :, 2] > 40)
    print("  blue-dominant share = %.3f" % float(blue_dominant.mean()))
    top_half = blue_dominant[:height // 2].mean() if height > 1 else 0.0
    bottom_half = blue_dominant[height // 2:].mean() if height > 1 else 0.0
    print("  blue share top-half = %.3f   bottom-half = %.3f" % (float(top_half), float(bottom_half)))


def column_profile(pixels, x_frac=0.52):
    """Vertical colour profile through the middle: cheap way to locate a disc."""
    height, width, channels = pixels.shape
    rgb = pixels[:, :, :3].astype(np.float32)
    if channels == 4:
        rgb = rgb * (pixels[:, :, 3:4].astype(np.float32) / 255.0)
    x = min(width - 1, int(width * x_frac))
    column = rgb[:, x]
    print("  column x=%d vertical profile:" % x)
    for index in range(20):
        y = min(height - 1, int(height * index / 20.0))
        colour = column[y]
        print("    y=%3d%% rgb=(%3.0f,%3.0f,%3.0f)" % (5 * index, colour[0], colour[1], colour[2]))


def ascii_preview(pixels, cols=76):
    """Character map of the frame: a readable substitute for looking at it."""
    height, width, channels = pixels.shape
    rgb = pixels[:, :, :3].astype(np.float32)
    if channels == 4:
        rgb = rgb * (pixels[:, :, 3:4].astype(np.float32) / 255.0)
    rows = max(1, int(cols * height / width / 2.0))
    ys = np.linspace(0, height, rows + 1).astype(int)
    xs = np.linspace(0, width, cols + 1).astype(int)
    print("  ascii preview (%dx%d cells):" % (cols, rows))
    for r in range(rows):
        line = []
        for c in range(cols):
            block = rgb[ys[r]:max(ys[r] + 1, ys[r + 1]), xs[c]:max(xs[c] + 1, xs[c + 1])]
            if block.size == 0:
                line.append(" ")
                continue
            red, green, blue = block[:, :, 0].mean(), block[:, :, 1].mean(), block[:, :, 2].mean()
            peak = max(red, green, blue)
            if peak < 12:
                line.append(" ")
            elif blue > red + 30 and blue > green + 10:
                line.append("B" if blue > 140 else "b")
            elif red > 150 and green > 150 and blue > 150:
                line.append("W")
            elif red > 120 and green > 80 and blue < 90:
                line.append("Y")
            elif green > red + 25 and green > blue + 10:
                line.append("g")
            elif peak < 70:
                line.append(".")
            elif peak < 130:
                line.append("-")
            else:
                line.append("+")
        print("    " + "".join(line))


def main(argv):
    if len(argv) < 2:
        print("usage: probe-screenshot.py <shot.png> [...]")
        return 2
    for path in argv[1:]:
        try:
            pixels = read_png(path)
        except Exception as exc:  # noqa: BLE001
            print("FAILED %s: %s" % (path, exc))
            continue
        band_stats(pixels, path)
        column_profile(pixels)
        ascii_preview(pixels)
        print("")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
