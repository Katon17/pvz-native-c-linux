"""Buat ikon aplikasi pvz-native dari gambar zombi + badge Tux.

Dijalankan sekali saat development; hasilnya ikut di-commit:
    python3 icons/make_icons.py

Sumber:
    icons/source-zombie.png  — gambar zombi (© Electronic Arts, lihat NOTICE §3c)
    icons/source-tux.png     — Tux, maskot Linux (Larry Ewing, CC-BY-SA 3.0)

Alasan memakai PIL dan bukan konversi SVG: renderer SVG bawaan ImageMagick
tidak mendukung gradient dan menghasilkan ikon hitam.

Logo Tux digambar sebagai badge di sudut kanan bawah, dengan cincin putih dan
bayangan halus supaya tetap terbaca di latar terang maupun gelap.
"""

from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
SCALE = 4                     # supersampling supaya tepi halus

EMERALD = (16, 74, 30, 255)
YELLOW_RING = (247, 190, 52, 255)


def _rounded_card(size: int, radius_ratio: float = 0.19) -> Image.Image:
    """Topeng sudut membulat, dipakai untuk memotong gambar zombi."""
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle(
        [0, 0, size - 1, size - 1],
        radius=int(size * radius_ratio),
        fill=255,
    )
    return mask


def _fit_square(image: Image.Image, size: int) -> Image.Image:
    """Skala gambar agar menutupi kotak (cover crop), lalu potong tengah."""
    width, height = image.size
    ratio = max(size / width, size / height)
    resized = image.resize(
        (max(1, int(round(width * ratio))), max(1, int(round(height * ratio)))),
        Image.LANCZOS,
    )
    left = (resized.width - size) // 2
    top = (resized.height - size) // 2
    return resized.crop((left, top, left + size, top + size))


def _tux_badge(canvas_size: int) -> tuple[Image.Image, int, int]:
    """Badge Tux dengan cincin putih + bayangan lembut."""
    badge = int(canvas_size * 0.40)

    # Lingkaran latar gelap supaya Tux (hitam) tetap kontras di latar kuning.
    disc = Image.new("RGBA", (badge, badge), (0, 0, 0, 0))
    draw = ImageDraw.Draw(disc)
    draw.ellipse([0, 0, badge - 1, badge - 1], fill=EMERALD)

    # Tux dimasukkan ke dalam lingkaran, menyisakan ruang untuk cincin.
    inner = int(badge * 0.76)
    tux = Image.open(HERE / "source-tux.png").convert("RGBA")
    tux = tux.resize((inner, inner), Image.LANCZOS)

    mask = Image.new("L", (inner, inner), 0)
    ImageDraw.Draw(mask).ellipse([0, 0, inner - 1, inner - 1], fill=255)

    offset = (badge - inner) // 2
    disc.paste(tux, (offset, offset), mask)

    # Cincin kuning tipis di luar, lalu putih sebagai pemisah dari gambar.
    ring = Image.new("RGBA", (badge, badge), (0, 0, 0, 0))
    ImageDraw.Draw(ring).ellipse(
        [0, 0, badge - 1, badge - 1],
        outline=YELLOW_RING,
        width=max(2, int(badge * 0.045)),
    )
    disc.alpha_composite(ring)

    return disc, badge, offset


def build_icon(px: int = 512) -> Image.Image:
    work = px * SCALE

    # --- gambar zombi sebagai kartu bersudut membulat
    zombie = Image.open(HERE / "source-zombie.png").convert("RGBA")
    card = _fit_square(zombie, work)
    card.putalpha(_rounded_card(work))

    canvas = Image.new("RGBA", (work, work), (0, 0, 0, 0))
    canvas.alpha_composite(card)

    # --- badge Tux di kanan bawah
    badge, badge_size, _ = _tux_badge(work)
    margin = int(work * 0.035)
    bx = work - badge_size - margin
    by = work - badge_size - margin

    # bayangan lembut di bawah badge
    shadow = Image.new("RGBA", (work, work), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse(
        [bx + int(work * 0.012), by + int(work * 0.022),
         bx + badge_size + int(work * 0.012), by + badge_size + int(work * 0.022)],
        fill=(0, 0, 0, 110),
    )
    shadow = shadow.filter(ImageFilter.GaussianBlur(int(work * 0.012)))
    canvas.alpha_composite(shadow)
    canvas.alpha_composite(badge, (bx, by))

    return canvas.resize((px, px), Image.LANCZOS)


def main() -> None:
    for px, name in ((48, "pvz-native-48.png"), (64, "pvz-native-64.png"),
                     (128, "pvz-native-128.png"), (256, "pvz-native-256.png"),
                     (512, "pvz-native-512.png")):
        icon = build_icon(px)
        out = HERE / name
        icon.save(out, "PNG", optimize=True)
        print(f"{out.name}: {out.stat().st_size} byte")

    # SVG resmi tetap ada (dipakai desktop file untuk hicolor/scalable), tapi
    # isinya sekarang hanya rujukan ke PNG 512 — lihat catatan di bawah.
    (HERE / "pvz-native.svg").write_text(SVG_STUB, encoding="utf-8")
    print("pvz-native.svg: ditulis (rujukan ke PNG 512)")


SVG_STUB = """<?xml version="1.0" encoding="UTF-8"?>
<!-- Ikon pvz-native. Raster di dalam SVG supaya satu berkas berlaku untuk
     semua ukuran tanpa perlu renderer gradient. Sumber: icons/source-zombie.png
     (© Electronic Arts) + Tux (Larry Ewing, CC-BY-SA 3.0). Lihat NOTICE 3c. -->
<svg xmlns="http://www.w3.org/2000/svg"
     xmlns:xlink="http://www.w3.org/1999/xlink"
     viewBox="0 0 512 512" width="512" height="512"
     role="img" aria-label="Plants vs. Zombies native Linux">
  <image width="512" height="512" xlink:href="pvz-native-512.png"/>
</svg>
"""


if __name__ == "__main__":
    main()
