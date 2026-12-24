"""Conversion of images to the arrays used by the algorithms."""

import io
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageOps, UnidentifiedImageError

from . import _native

MAX_PIXELS = 2_000_000
MAX_BYTES = 20_000_000

Region = tuple[int, int, int, int]  # x, y, width, height


class InvalidImage(ValueError):
    pass


def _open(data: bytes, name: str) -> Image.Image:
    try:
        image = Image.open(io.BytesIO(data))
        if image.width * image.height > MAX_PIXELS:
            raise InvalidImage(f"{name}: larger than {MAX_PIXELS} pixels.")
        image.load()
        return ImageOps.exif_transpose(image)
    except (UnidentifiedImageError, OSError, Image.DecompressionBombError) as e:
        raise InvalidImage(f"{name}: not a valid image.") from e


def read_image(data: bytes) -> np.ndarray:
    """BGR image, as OpenCV expects."""
    rgb = np.asarray(_open(data, "image").convert("RGB"))
    return np.ascontiguousarray(rgb[:, :, ::-1])


def read_mask(data: bytes, name: str, shape: tuple[int, int]) -> np.ndarray:
    """True at the pixels that are neither black nor transparent."""
    rgba = np.asarray(_open(data, name).convert("RGBA"))
    if rgba.shape[:2] != shape:
        raise InvalidImage(f"{name}: its size differs from the size of the image.")
    return (rgba[:, :, :3].max(axis=2) > 127) & (rgba[:, :, 3] > 127)


def make_seeds(
    foreground: np.ndarray, background: np.ndarray, region: Region | None
) -> np.ndarray:
    """Seeds image, whose colors are the labels.

    Everything outside the region is background. Without a region, the object can
    be anywhere in the image.
    """
    height, width = foreground.shape
    x, y, w, h = region or (0, 0, width, height)
    if w < 1 or h < 1 or x < 0 or y < 0 or x + w > width or y + h > height:
        raise InvalidImage("region: not inside the image.")
    if not foreground.any():
        raise InvalidImage("foreground: at least one pixel must be marked.")

    seeds = np.zeros((height, width, 3), np.uint8)
    seeds[y : y + h, x : x + w] = _native.REGION_COLOR
    seeds[background] = _native.BACKGROUND_COLOR
    seeds[foreground] = _native.FOREGROUND_COLOR
    return seeds


def encode_mask(mask: np.ndarray) -> bytes:
    png = io.BytesIO()
    Image.fromarray(mask.astype(np.uint8) * 255).save(png, "PNG")
    return png.getvalue()


@lru_cache(maxsize=16)
def read_sample_seeds(path: Path) -> tuple[bytes, bytes, Region]:
    """Foreground mask, background mask and region of a grabcut object."""
    seeds = _native.read_grabcut_object(str(path))["seeds"]

    def label(color) -> np.ndarray:
        return (seeds == np.array(color, np.uint8)).all(axis=2)

    height, width = seeds.shape[:2]
    rows, columns = np.nonzero(label(_native.REGION_COLOR))
    region = (0, 0, width, height)
    if rows.size:
        x, y = int(columns.min()), int(rows.min())
        region = (x, y, int(columns.max()) - x + 1, int(rows.max()) - y + 1)
    return (
        encode_mask(label(_native.FOREGROUND_COLOR)),
        encode_mask(label(_native.BACKGROUND_COLOR)),
        region,
    )
