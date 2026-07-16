from pathlib import Path

from PIL import ExifTags, Image


ROOT = Path(__file__).resolve().parents[1]
INPUT_DIR = ROOT / "examples" / "input"
EXPECTED = [f"image_{index:02d}.jpg" for index in range(1, 8)]


def main() -> None:
    images = sorted(INPUT_DIR.glob("*.jpg"))
    names = [path.name for path in images]
    if names != EXPECTED:
        raise AssertionError(f"expected {EXPECTED}, got {names}")

    for path in images:
        with Image.open(path) as image:
            if image.size != (640, 480):
                raise AssertionError(f"{path.name}: unexpected size {image.size}")
            exif = {
                ExifTags.TAGS.get(key, str(key)): value
                for key, value in image.getexif().items()
            }
            if exif not in ({}, {"Orientation": 1}):
                raise AssertionError(f"{path.name}: unexpected EXIF metadata {exif}")

    print("dataset contract: OK (7 images, 640x480, no sensitive EXIF)")


if __name__ == "__main__":
    main()
