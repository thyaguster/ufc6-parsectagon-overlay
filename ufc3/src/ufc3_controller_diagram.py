"""Generate Xbox One controller diagrams and pack/unpack EA chunkzip BC7 GNFs for UFC 3."""
from __future__ import annotations

from pathlib import Path
import struct
import sys
import zlib

_REPO_UFC4_SRC = Path(__file__).resolve().parents[2] / "ufc4" / "src"
for _p in (str(_REPO_UFC4_SRC), str(_REPO_UFC4_SRC / "ufc4_keyboard")):
    if _p not in sys.path:
        sys.path.insert(0, _p)

from keyboard_art import FONT, pillow  # noqa: E402

W, H = 660, 420
S = 4  # 4x supersampling for crisp line art
LINE_COLOR = (90, 109, 118, 255)
MUTED_LINE = (145, 160, 168, 255)
PTR_COLOR = (90, 109, 118, 190)


def unchunkzip(raw: bytes) -> bytes:
    """Decompress an EA chunkzip v2 blob using eboot.bin's exact 8-byte chunk header rule."""
    magic, ver, decomp_sz, _, num_chunks, align = struct.unpack_from(">8sIIIII", raw, 0)
    if magic != b"chunkzip" or ver != 2:
        raise ValueError(f"Unexpected chunkzip header: {magic!r} v{ver}")
    pos = 0x20
    out = bytearray()
    for _ in range(num_chunks):
        pad = (align - (pos % align) - 8) % align
        hdr_pos = pos + pad
        comp_sz, flags = struct.unpack_from(">II", raw, hdr_pos)
        data_pos = hdr_pos + 8
        chunk = raw[data_pos:data_pos + comp_sz]
        out += zlib.decompress(chunk, -15) if flags == 1 else chunk
        pos = data_pos + comp_sz
    if len(out) != decomp_sz:
        raise ValueError(f"chunkzip size mismatch: got {len(out)}, expected {decomp_sz}")
    return bytes(out)


def pack_chunkzip(payload: bytes, target_size: int) -> bytes:
    """Compress payload into EA chunkzip v2 format, padded to target_size."""
    chunk_sz = 131072
    align = 16
    chunks = [payload[i:i + chunk_sz] for i in range(0, len(payload), chunk_sz)]
    buf = bytearray(0x20)
    struct.pack_into(">8sIIIII", buf, 0, b"chunkzip", 2, len(payload), chunk_sz, len(chunks), align)
    for chunk in chunks:
        comp_obj = zlib.compressobj(6, zlib.DEFLATED, -15)
        comp = comp_obj.compress(chunk) + comp_obj.flush()
        flags = 1
        if len(comp) >= len(chunk):
            comp = chunk
            flags = 0
        pos = len(buf)
        pad = (align - (pos % align) - 8) % align
        buf += b"\x00" * pad + struct.pack(">II", len(comp), flags) + comp
    if len(buf) > target_size:
        raise ValueError(f"chunkzip ({len(buf)}) exceeds target allocation ({target_size})")
    return bytes(buf) + b"\x00" * (target_size - len(buf))


def _pt(x: float, y: float) -> tuple[float, float]:
    return (x * S, y * S)


def _bezier(p0, p1, p2, p3, steps: int = 24) -> list[tuple[float, float]]:
    pts = []
    for i in range(steps + 1):
        t = i / steps
        u = 1.0 - t
        x = (u**3) * p0[0] + 3 * (u**2) * t * p1[0] + 3 * u * (t**2) * p2[0] + (t**3) * p3[0]
        y = (u**3) * p0[1] + 3 * (u**2) * t * p1[1] + 3 * u * (t**2) * p2[1] + (t**3) * p3[1]
        pts.append((x, y))
    return pts


def _mirror_x(pts: list[tuple[float, float]], cx: float = 330.0) -> list[tuple[float, float]]:
    return [(2 * cx - x, y) for x, y in pts]


def _stroke(draw, pts: list[tuple[float, float]], width: float = 1.6, color=LINE_COLOR, closed: bool = False):
    spts = [_pt(x, y) for x, y in pts]
    if closed:
        spts.append(spts[0])
    draw.line(spts, fill=color, width=max(1, round(width * S)), joint="curve")


def _circle(draw, cx: float, cy: float, r: float, width: float = 1.5, fill=None, outline=LINE_COLOR):
    draw.ellipse(
        (_pt(cx - r, cy - r), _pt(cx + r, cy + r)),
        fill=fill,
        outline=outline,
        width=max(1, round(width * S)),
    )


def _rounded(draw, x0: float, y0: float, x1: float, y1: float, r: float, width: float = 1.2, outline=LINE_COLOR):
    draw.rounded_rectangle(
        (_pt(x0, y0), _pt(x1, y1)),
        radius=round(r * S),
        outline=outline,
        width=max(1, round(width * S)),
    )


def render_xbox_diagram(width: int = W, height: int = H, mode: str = "striking"):
    """Render a crisp, transparent-body Xbox One controller line-art diagram."""
    Image, ImageDraw, ImageFont = pillow()
    im = Image.new("RGBA", (width * S, height * S), (0, 0, 0, 0))
    draw = ImageDraw.Draw(im)

    font_sm = ImageFont.truetype(str(FONT), 11 * S)
    font_btn = ImageFont.truetype(str(FONT), 17 * S)

    # Triggers (LT / RT) - smooth rounded caps
    lt = (
        _bezier((110, 74), (112, 44), (124, 37), (144, 37), 16)
        + _bezier((144, 37), (164, 37), (174, 46), (176, 68), 16)
    )
    _stroke(draw, lt, width=1.6)
    _stroke(draw, _mirror_x(lt), width=1.6)
    draw.text(_pt(143, 52), "LT", fill=MUTED_LINE, font=font_sm, anchor="mm")
    draw.text(_pt(517, 52), "RT", fill=MUTED_LINE, font=font_sm, anchor="mm")

    # Bumpers (LB / RB) - contoured wrap-around Xbox One shoulders
    lb = (
        _bezier((90, 102), (96, 74), (118, 65), (154, 65), 16)
        + _bezier((154, 65), (186, 65), (206, 72), (212, 86), 14)
        + _bezier((212, 86), (178, 86), (132, 92), (90, 102), 16)
    )
    _stroke(draw, lb, width=1.6, closed=True)
    _stroke(draw, _mirror_x(lb), width=1.6, closed=True)
    draw.text(_pt(148, 79), "LB", fill=MUTED_LINE, font=font_sm, anchor="mm")
    draw.text(_pt(512, 79), "RB", fill=MUTED_LINE, font=font_sm, anchor="mm")

    # Xbox One outer shell (left half mirrored cleanly for exact symmetry)
    left_shell = (
        _bezier((330, 78), (270, 78), (235, 81), (212, 86), 16)
        + _bezier((90, 102), (62, 134), (42, 196), (26, 286), 24)
        + _bezier((26, 286), (16, 338), (34, 376), (76, 378), 20)
        + _bezier((76, 378), (120, 380), (150, 344), (182, 304), 20)
        + _bezier((182, 304), (196, 288), (220, 286), (330, 286), 18)
    )
    right_shell = list(reversed(_mirror_x(left_shell)))
    _stroke(draw, left_shell + right_shell, width=2.0, closed=True)

    # Top glossy Xbox One bezel accent line + subtle center guide bump
    bezel_l = _bezier((96, 108), (156, 94), (242, 91), (330, 91), 24)
    _stroke(draw, bezel_l + list(reversed(_mirror_x(bezel_l))), width=1.2, color=MUTED_LINE)

    # Xbox Guide Sphere button (with curved X)
    _circle(draw, 330, 126, 17, width=1.6)
    _stroke(draw, _bezier((319, 117), (326, 123), (334, 131), (340, 136), 10), width=1.8)
    _stroke(draw, _bezier((341, 117), (334, 123), (326, 131), (320, 136), 10), width=1.8)

    # View (overlapping windows) & Menu (3 bars) buttons
    _circle(draw, 278, 174, 10.5, width=1.4)
    _rounded(draw, 272, 169, 279, 175, 1, width=1.0)
    _rounded(draw, 277, 173, 284, 179, 1, width=1.0)
    _circle(draw, 382, 174, 10.5, width=1.4)
    for dy in (-3.2, 0, 3.2):
        _stroke(draw, [(377, 174 + dy), (387, 174 + dy)], width=1.2)

    # Left Thumbstick (upper-left: cx=178, cy=176)
    _circle(draw, 178, 176, 33, width=1.5)
    _circle(draw, 178, 176, 23, width=1.5)
    _circle(draw, 178, 176, 17, width=1.0, outline=MUTED_LINE)

    # D-Pad (lower-left: cx=238, cy=238)
    _circle(draw, 238, 238, 32, width=1.1, outline=MUTED_LINE)
    dpad_cross = [
        (230, 212), (246, 212), (246, 230), (264, 230), (264, 246), (246, 246),
        (246, 264), (230, 264), (230, 246), (212, 246), (212, 230), (230, 230),
    ]
    _stroke(draw, dpad_cross, width=1.5, closed=True)

    # Right Thumbstick (lower-right: cx=422, cy=238)
    _circle(draw, 422, 238, 33, width=1.5)
    _circle(draw, 422, 238, 23, width=1.5)
    _circle(draw, 422, 238, 17, width=1.0, outline=MUTED_LINE)

    # Face Buttons (Y, B, A, X) centered at (484, 176)
    _circle(draw, 484, 176, 52, width=1.1, outline=MUTED_LINE)
    face_buttons = [
        (484, 138, "Y", (196, 148, 24, 255)),
        (522, 176, "B", (184, 48, 56, 255)),
        (484, 214, "A", (48, 148, 68, 255)),
        (446, 176, "X", (44, 108, 186, 255)),
    ]
    for bx, by, lbl, col in face_buttons:
        _circle(draw, bx, by, 15.5, width=1.6, outline=col)
        draw.text(_pt(bx, by), lbl, fill=col, font=font_btn, anchor="mm")

    out = im.resize((width, height), Image.Resampling.LANCZOS)
    pdraw = ImageDraw.Draw(out)

    if height == 460:
        pdraw.line([(4, 2), (143, 2), (143, 38)], fill=PTR_COLOR, width=1)           # LT
        pdraw.line([(328, 2), (328, 25)], fill=PTR_COLOR, width=1)                   # Low Block stem
        pdraw.line([(153, 40), (153, 25), (503, 25), (503, 40)], fill=PTR_COLOR, width=1)
        pdraw.line([(655, 2), (513, 2), (513, 38)], fill=PTR_COLOR, width=1)         # RT
        pdraw.line([(4, 89), (124, 89)], fill=PTR_COLOR, width=1)                    # LB
        pdraw.line([(655, 89), (536, 89)], fill=PTR_COLOR, width=1)                  # RB
        pdraw.line([(655, 156), (528, 156), (498, 138)], fill=PTR_COLOR, width=1)    # Y
        pdraw.line([(655, 223), (558, 223), (535, 184)], fill=PTR_COLOR, width=1)    # B
        pdraw.line([(655, 290), (506, 290), (484, 230)], fill=PTR_COLOR, width=1)    # A
        pdraw.line([(655, 346), (446, 346), (446, 192)], fill=PTR_COLOR, width=1)    # X
        if mode == "standup":
            pdraw.line([(4, 218), (112, 218), (238, 238)], fill=PTR_COLOR, width=1)  # Taunts -> D-Pad
        if mode in ("standup", "clinch"):
            pdraw.line([(201, 430), (230, 430), (230, 290), (178, 194)], fill=PTR_COLOR, width=1)
        pdraw.line([(453, 419), (426, 419), (426, 256)], fill=PTR_COLOR, width=1)
        if mode == "standup":
            pdraw.line([(453, 449), (426, 449), (426, 419)], fill=PTR_COLOR, width=1)
    else:
        pdraw.line([(0, 3), (140, 3), (140, 38)], fill=PTR_COLOR, width=1)
        pdraw.line([(0, 82), (124, 82)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 3), (520, 3), (520, 38)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 82), (536, 82)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 159), (530, 159), (498, 138)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 212), (558, 212), (535, 184)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 265), (506, 265), (484, 230)], fill=PTR_COLOR, width=1)
        pdraw.line([(659, 318), (446, 318), (446, 192)], fill=PTR_COLOR, width=1)
        pdraw.line([(216, 415), (178, 415), (178, 194)], fill=PTR_COLOR, width=1)
        pdraw.line([(446, 415), (422, 415), (422, 256)], fill=PTR_COLOR, width=1)
        if mode == "striking":
            pdraw.line([(0, 176), (112, 176), (238, 214)], fill=PTR_COLOR, width=1)
            pdraw.line([(0, 211), (100, 211), (216, 238)], fill=PTR_COLOR, width=1)
            pdraw.line([(0, 246), (132, 246), (238, 262)], fill=PTR_COLOR, width=1)
            pdraw.line([(0, 281), (260, 281), (260, 246)], fill=PTR_COLOR, width=1)

    return out


def encode_chunkzip_diagram(orig_chunkzip: bytes, mode: str = "striking") -> bytes:
    """Replace the BC7 GNF inside a chunkzip controller diagram with the Xbox One diagram."""
    from ufc4_gnf_codec import bc7_mode6, dimensions, tile_offset
    orig_gnf = unchunkzip(orig_chunkzip)
    w, h = dimensions(orig_gnf)
    rgba = render_xbox_diagram(width=w, height=h, mode=mode).tobytes()
    blocks_w, blocks_h = (w + 3) // 4, (h + 3) // 4
    pitch = ((blocks_w + 7) // 8) * 8
    body = bytearray(bc7_mode6([(0, 0, 0, 0)] * 16) * ((len(orig_gnf) - 256) // 16))
    for y in range(blocks_h):
        for x in range(blocks_w):
            block = []
            for dy in range(4):
                for dx in range(4):
                    px, py = x * 4 + dx, y * 4 + dy
                    if px >= w or py >= h:
                        block.append((0, 0, 0, 0))
                    else:
                        at = (py * w + px) * 4
                        block.append(tuple(rgba[at:at + 4]))
            offset = tile_offset(x, y, pitch)
            body[offset:offset + 16] = bc7_mode6(block)
    return pack_chunkzip(orig_gnf[:256] + bytes(body), len(orig_chunkzip))
