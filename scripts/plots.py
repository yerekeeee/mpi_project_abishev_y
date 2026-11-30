"""Графики времени, ускорения и эффективности + PNG-версии изображений и схема декомпозиции.
Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
Запуск из корня проекта: python3 scripts/plots.py
"""
import csv
import os
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np
from PIL import Image

R = "results"
os.makedirs(R, exist_ok=True)
plt.rcParams.update({"font.size": 11, "axes.grid": True, "grid.alpha": 0.3})

# ---------- таблица времени (минимум из повторов) ----------
best = defaultdict(lambda: float("inf"))
with open(f"{R}/timings.csv") as f:
    for row in csv.DictReader(f):
        key = (int(row["nx"]), int(row["p"]))
        best[key] = min(best[key], float(row["time"]))

sizes = sorted({n for n, _ in best})
procs = sorted({p for _, p in best})
colors = {1024: "#2a6fdb", 2048: "#e07b00", 4096: "#1b9e5a"}

with open(f"{R}/summary.csv", "w") as f:
    f.write("N,p,time_s,speedup,efficiency_pct\n")
    for n in sizes:
        t1 = best[(n, 1)]
        for p in procs:
            tp = best[(n, p)]
            f.write(f"{n},{p},{tp:.6f},{t1 / tp:.3f},{100 * t1 / tp / p:.1f}\n")


def plot(kind, ylabel, fname):
    fig, ax = plt.subplots(figsize=(7, 4.5))
    for n in sizes:
        t1 = best[(n, 1)]
        tp = np.array([best[(n, p)] for p in procs])
        y = {"time": tp, "speedup": t1 / tp, "eff": 100 * t1 / tp / np.array(procs)}[kind]
        ax.plot(procs, y, "o-", color=colors.get(n), lw=2, label=f"{n}×{n}")
    if kind == "speedup":
        ax.plot(procs, procs, "--", color="gray", label="идеальное S = p")
    if kind == "eff":
        ax.axhline(100, ls="--", color="gray", label="идеал 100 %")
    if kind in ("time", "speedup"):
        ax.set_yscale("log", base=2 if kind == "speedup" else 10)
    if kind == "speedup":
        ax.set_yticks(procs)
        ax.set_yticklabels(procs)
    ax.set_xscale("log", base=2)
    ax.set_xticks(procs)
    ax.set_xticklabels(procs)
    ax.set_xlabel("Число процессов p")
    ax.set_ylabel(ylabel)
    ax.legend()
    fig.tight_layout()
    fig.savefig(f"{R}/{fname}", dpi=150)
    plt.close(fig)


plot("time", "Время 100 итераций, с", "plot_time.png")
plot("speedup", "Ускорение S_p = t1 / tp", "plot_speedup.png")
plot("eff", "Эффективность E_p, %", "plot_efficiency.png")

# ---------- PNG-копии изображений ----------
def read_p2(path):
    toks = []
    with open(path) as f:
        for line in f:
            line = line.split("#", 1)[0]
            toks += line.split()
    nx, ny = int(toks[1]), int(toks[2])
    return np.array(toks[4:4 + nx * ny], dtype=np.uint8).reshape(ny, nx)


pairs = [("images/camera.pgm", "Исходное")] + [
    (f"{R}/camera_{n}.pgm", f"{n} итерац." if n > 1 else "1 итерация") for n in (1, 10, 50, 100)]
imgs = []
for path, _ in pairs:
    if os.path.exists(path):
        a = read_p2(path)
        Image.fromarray(a).save(path.replace(".pgm", ".png").replace("images/", f"{R}/"))
        imgs.append(a)
if len(imgs) == len(pairs):
    fig, axs = plt.subplots(1, 5, figsize=(15, 3.6))
    for ax, a, (_, title) in zip(axs, imgs, pairs):
        ax.imshow(a, cmap="gray", vmin=0, vmax=255)
        ax.set_title(title)
        ax.axis("off")
    fig.tight_layout()
    fig.savefig(f"{R}/blur_series.png", dpi=130)
    plt.close(fig)

# ---------- схема декомпозиции (пример: Ny = 10, p = 4) ----------
ny, p = 10, 4
counts = [ny // p + (r < ny % p) for r in range(p)]
fig, ax = plt.subplots(figsize=(9, 6.2))
pal = ["#cfe0fb", "#fde1c2", "#cdeedb", "#f3d0e6"]
y, gap = 0.0, 0.9
for r in range(p):
    h = counts[r]
    top = y
    if r > 0:   # верхняя теневая строка
        ax.add_patch(mpatches.Rectangle((0, top), 10, 0.5, fc="white", ec="#555", hatch="///", lw=1))
        top += 0.5
    ax.add_patch(mpatches.Rectangle((0, top), 10, h, fc=pal[r], ec="#333", lw=1.5))
    for k in range(1, h):
        ax.plot([0, 10], [top + k, top + k], color="#888", lw=0.5)
    ax.text(5, top + h / 2, f"Rank {r}\nсобственные строки: {h}", ha="center", va="center", fontsize=11)
    bottom = top + h
    if r < p - 1:  # нижняя теневая строка
        ax.add_patch(mpatches.Rectangle((0, bottom), 10, 0.5, fc="white", ec="#555", hatch="///", lw=1))
        bottom += 0.5
    if r < p - 1:
        yc = bottom + gap / 2
        ax.annotate("", xy=(10.9, yc - 0.6), xytext=(10.9, yc + 0.6),
                    arrowprops=dict(arrowstyle="<->", color="#c62828", lw=2))
        ax.text(11.2, yc, "MPI_Sendrecv\n(обмен граничными\nстроками)", va="center", fontsize=9, color="#c62828")
    y = bottom + gap
ax.set_xlim(-0.5, 15)
ax.set_ylim(y, -0.5)
ax.axis("off")
ax.legend(handles=[mpatches.Patch(fc=pal[0], ec="#333", label="Собственные строки"),
                   mpatches.Patch(fc="white", ec="#555", hatch="///", label="Теневые (ghost) строки")],
          loc="lower right", fontsize=9)
ax.set_title(f"Горизонтальная декомпозиция: Ny = {ny}, p = {p} (Ny не делится на p)")
fig.tight_layout()
fig.savefig(f"{R}/decomposition.png", dpi=150)
plt.close(fig)
print("Графики и изображения сохранены в", R)
