from __future__ import annotations

from collections.abc import Callable
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "apps" / "mobile" / "assets" / "images"
TAB_DIR = ASSETS / "tabIcons"
SUPERSAMPLE = 8
WHITE = (255, 255, 255, 255)
NAVY = (11, 18, 32, 255)
ICE = (92, 200, 255, 255)
PILL_WHITE = (240, 246, 255, 255)
ADAPTIVE_SAFE_SCALE = 0.85

Painter = Callable[[ImageDraw.ImageDraw, float], None]


def status_icon(draw: ImageDraw.ImageDraw, unit: float) -> None:
    stroke = round(2 * unit)
    draw.rounded_rectangle(
        [9 * unit, 2 * unit, 15 * unit, 16 * unit],
        radius=3 * unit,
        outline=WHITE,
        width=stroke,
    )
    draw.ellipse([6.5 * unit, 13 * unit, 17.5 * unit, 22.5 * unit], fill=WHITE)
    draw.rectangle([11 * unit, 8 * unit, 13 * unit, 15 * unit], fill=WHITE)


def history_icon(draw: ImageDraw.ImageDraw, unit: float) -> None:
    stroke = round(2 * unit)
    draw.line(
        [(3 * unit, 3 * unit), (3 * unit, 21 * unit), (21 * unit, 21 * unit)],
        fill=WHITE,
        width=stroke,
    )
    points = [
        (6 * unit, 16 * unit),
        (10 * unit, 11 * unit),
        (14 * unit, 14 * unit),
        (20 * unit, 6 * unit),
    ]
    draw.line(points, fill=WHITE, width=stroke, joint="curve")
    for x, y in points:
        draw.ellipse(
            [x - 1.6 * unit, y - 1.6 * unit, x + 1.6 * unit, y + 1.6 * unit], fill=WHITE
        )


def events_icon(draw: ImageDraw.ImageDraw, unit: float) -> None:
    stroke = round(2 * unit)
    draw.chord(
        [5 * unit, 3 * unit, 19 * unit, 21 * unit],
        180,
        360,
        outline=WHITE,
        width=stroke,
    )
    draw.line([(5 * unit, 12 * unit), (5 * unit, 17 * unit)], fill=WHITE, width=stroke)
    draw.line(
        [(19 * unit, 12 * unit), (19 * unit, 17 * unit)], fill=WHITE, width=stroke
    )
    draw.line(
        [(3 * unit, 17.5 * unit), (21 * unit, 17.5 * unit)], fill=WHITE, width=stroke
    )
    draw.ellipse([10 * unit, 18.5 * unit, 14 * unit, 22.5 * unit], fill=WHITE)


def control_icon(draw: ImageDraw.ImageDraw, unit: float) -> None:
    stroke = round(2 * unit)
    for y, knob in ((6, 15), (12, 8), (18, 13)):
        draw.line(
            [(3 * unit, y * unit), (21 * unit, y * unit)], fill=WHITE, width=stroke
        )
        draw.ellipse(
            [
                (knob - 2.6) * unit,
                (y - 2.6) * unit,
                (knob + 2.6) * unit,
                (y + 2.6) * unit,
            ],
            fill=WHITE,
        )


def render(painter: Painter, size: int) -> Image.Image:
    big = size * SUPERSAMPLE
    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    painter(ImageDraw.Draw(image), big / 24)
    return image.resize((size, size), Image.Resampling.LANCZOS)


def write_tab_icons() -> None:
    TAB_DIR.mkdir(parents=True, exist_ok=True)
    painters = {
        "status": status_icon,
        "history": history_icon,
        "events": events_icon,
        "control": control_icon,
    }
    for name, painter in painters.items():
        for scale, suffix in ((1, ""), (2, "@2x"), (3, "@3x")):
            render(painter, 24 * scale).save(TAB_DIR / f"{name}{suffix}.png")


def capsule(size: int, scale: float) -> Image.Image:
    big = size * SUPERSAMPLE
    width, height = round(big * 0.62 * scale), round(big * 0.26 * scale)
    left, top = (big - width) // 2, (big - height) // 2
    box = [left, top, left + width, top + height]
    whole = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    ImageDraw.Draw(whole).rounded_rectangle(box, radius=height // 2, fill=PILL_WHITE)
    cold = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    ImageDraw.Draw(cold).rounded_rectangle(box, radius=height // 2, fill=ICE)
    right_half = Image.new("L", (big, big), 0)
    ImageDraw.Draw(right_half).rectangle([big // 2, 0, big, big], fill=255)
    whole.paste(
        cold, (0, 0), Image.composite(cold.getchannel("A"), right_half, right_half)
    )
    return whole.rotate(45, resample=Image.Resampling.BICUBIC).resize(
        (size, size), Image.Resampling.LANCZOS
    )


def write_icon(path: Path, size: int, background, scale: float) -> None:
    image = Image.new("RGBA", (size, size), background)
    image.alpha_composite(capsule(size, scale))
    image.save(path)


def main() -> None:
    write_tab_icons()
    transparent = (0, 0, 0, 0)
    write_icon(ASSETS / "icon.png", 1024, NAVY, 1.0)
    write_icon(
        ASSETS / "android-icon-foreground.png", 512, transparent, ADAPTIVE_SAFE_SCALE
    )
    Image.new("RGBA", (512, 512), NAVY).save(ASSETS / "android-icon-background.png")
    write_icon(ASSETS / "splash-icon.png", 512, transparent, 1.0)
    write_icon(ASSETS / "favicon.png", 96, NAVY, 1.0)


if __name__ == "__main__":
    main()
