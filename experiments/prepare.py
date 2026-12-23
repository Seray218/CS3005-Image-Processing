"""Run from experiments/. Only the three supplied JPEGs are read."""
from pathlib import Path
from PIL import Image, ImageOps

for folder in ("clean", "noisy", "filtered", "canny", "figures"):
    Path(folder).mkdir(exist_ok=True)

for name in ("portre", "building", "tree"):
    with Image.open(Path("../data") / (name + ".jpg")) as source:
        im = ImageOps.exif_transpose(source)
        w, h = im.size
        side = min(w, h)
        x, y = (w-side)//2, (h-side)//2
        box = x, y, x+side, y+side
        gray = im.crop(box).convert("L").resize((256,256), Image.Resampling.LANCZOS)
        print(name, im.size, box)
        samples = gray.tobytes()
        with open(f"clean/{name}.pgm", "w", encoding="ascii") as out:
            out.write("P2\n256 256\n255\n")
            for i in range(0, len(samples), 16):
                print(*samples[i:i+16], file=out)
