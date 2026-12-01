"""Generates JAILBREAK 3D textures (PNG) and the night skybox faces. Run from repo root."""
import math, random
from PIL import Image

def save(img, path): img.save("data/textures/" + path)

def noise_img(size, base, var, seed):
    rnd = random.Random(seed)
    img = Image.new("RGB", (size, size))
    for y in range(size):
        for x in range(size):
            d = rnd.randint(-var, var)
            img.putpixel((x, y), tuple(max(0, min(255, c + d)) for c in base))
    return img

def brick():
    rnd = random.Random(1)
    s, bw, bh = 128, 32, 16
    img = Image.new("RGB", (s, s), (70, 66, 74))
    for row in range(s // bh):
        off = (bw // 2) * (row % 2)
        for col in range(-1, s // bw + 1):
            tint = rnd.randint(-12, 12)
            base = (118 + tint, 108 + tint, 112 + tint)
            for y in range(row * bh + 1, row * bh + bh - 1):
                for x in range(col * bw + off + 1, col * bw + off + bw - 1):
                    if 0 <= x < s:
                        d = rnd.randint(-8, 8)
                        img.putpixel((x, y), tuple(max(0, min(255, c + d)) for c in base))
    return img

def concrete():
    img = noise_img(128, (72, 74, 80), 10, 2)
    for i in range(0, 128, 64):  # floor tile seams
        for t in range(128):
            img.putpixel((i, t), (50, 52, 58)); img.putpixel((t, i), (50, 52, 58))
    return img

def door():
    img = Image.new("RGB", (64, 64), (40, 42, 48))
    for x in range(4, 64, 10):
        for y in range(64):
            for dx in range(3):
                img.putpixel((x + dx, y), (150 - dx * 30, 150 - dx * 30, 160 - dx * 30))
    for y in (6, 30, 56):
        for x in range(64):
            img.putpixel((x, y), (120, 120, 130)); img.putpixel((x, y + 1), (90, 90, 100))
    return img

def sky_face(face, seed, size=256):
    rnd = random.Random(seed)
    img = Image.new("RGB", (size, size))
    for y in range(size):
        for x in range(size):
            # direction for the gradient: up is +y
            u, v = (x + 0.5) / size * 2 - 1, (y + 0.5) / size * 2 - 1
            if face == "py": h = 1.0
            elif face == "ny": h = -1.0
            else: h = -v / math.sqrt(1 + u * u + v * v)
            t = max(0.0, min(1.0, h * 0.5 + 0.5))
            c = (int(8 + 20 * (1 - t)), int(10 + 22 * (1 - t)), int(30 + 40 * (1 - t)))
            img.putpixel((x, y), c)
    if face != "ny":
        for _ in range(260):
            x, y = rnd.randrange(size), rnd.randrange(size)
            b = rnd.randint(140, 255)
            img.putpixel((x, y), (b, b, min(255, b + 20)))
    return img

save(brick(), "brick.png")
save(concrete(), "concrete.png")
save(door(), "door.png")
for i, f in enumerate(["px", "nx", "py", "ny", "pz", "nz"]):
    sky_face(f, i).save(f"data/textures/sky/{f}.png")
print("textures written")
