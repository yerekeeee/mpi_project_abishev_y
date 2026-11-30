"""Подготовка входных изображений P2 PGM: camera (512x512) и масштабированные 1024, 2048, 4096.
Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
Требуется: pip3 install numpy scikit-image pillow
"""
import os
import numpy as np
from PIL import Image
from skimage import data

os.makedirs("images", exist_ok=True)


def save_p2(path, a):
    a = np.asarray(a, dtype=np.uint8)
    ny, nx = a.shape
    with open(path, "w") as f:
        f.write(f"P2\n# test image camera (scikit-image)\n{nx} {ny}\n255\n")
        np.savetxt(f, a, fmt="%d")


cam = data.camera()
save_p2("images/camera.pgm", cam)
for n in (1024, 2048, 4096):
    big = Image.fromarray(cam).resize((n, n), Image.BICUBIC)
    save_p2(f"images/camera_{n}.pgm", np.array(big))
    print("создан images/camera_%d.pgm" % n)
