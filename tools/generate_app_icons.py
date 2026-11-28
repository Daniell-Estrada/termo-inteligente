from __future__ import annotations

import math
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

Painter = Callable[[ImageDraw.ImageDraw, float], None]


def snowflake(
    draw: ImageDraw.ImageDraw, cx: float, cy: float, radius: float, width: float, color
) -> None:
    for arm in range(6):
        angle = arm * math.pi / 3 - math.pi / 2
        end = (cx + radius * math.cos(angle), cy + radius * math.sin(angle))
        draw.line([(cx, cy), end], fill=color, width=round(width))
        branch_root = (
            cx + radius * 0.58 * math.cos(angle),
            cy + radius * 0.58 * math.sin(angle),
        )
        for side in (-0.75, 0.75):
            branch_end = (
                branch_root[0] + radius * 0.32 * math.cos(angle + side),
                branch_root[1] + radius * 0.32 * math.sin(angle + side),
            )
            draw.line([branch_root, branch_end], fill=color, width=round(width))
    draw.ellipse([cx - width, cy - width, cx + width, cy + width], fill=color)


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


def write_app_icon(path: Path, size: int, background) -> None:
    big = size * 2
    image = Image.new("RGBA", (big, big), background)
    draw = ImageDraw.Draw(image)
    if background[3] > 0:
        draw.ellipse(
            [big * 0.17, big * 0.17, big * 0.83, big * 0.83],
            outline=ICE,
            width=round(big * 0.018),
        )
    snowflake(draw, big / 2, big / 2, big * 0.26, big * 0.035, WHITE)
    image.resize((size, size), Image.Resampling.LANCZOS).save(path)


def main() -> None:
    write_tab_icons()
    write_app_icon(ASSETS / "icon.png", 1024, NAVY)
    write_app_icon(ASSETS / "android-icon-foreground.png", 512, (0, 0, 0, 0))
    Image.new("RGBA", (512, 512), NAVY).save(ASSETS / "android-icon-background.png")
    write_app_icon(ASSETS / "splash-icon.png", 512, (0, 0, 0, 0))
    write_app_icon(ASSETS / "favicon.png", 96, NAVY)


if __name__ == "__main__":
    main()
