import sys
import os
import glob
import argparse
import numpy as np
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D


def plot_2d(data, filepath):
    plt.figure(figsize=(8, 6))
    im = plt.imshow(
        data, origin="lower", extent=[0, 1, 0, 1], cmap="jet", interpolation="bilinear"
    )
    plt.colorbar(im, label="u(x,y)")
    plt.title("Решение уравнения Пуассона")
    plt.xlabel("x")
    plt.ylabel("y")
    out_png = os.path.join(
        os.path.dirname(filepath),
        f"plot_{os.path.splitext(os.path.basename(filepath))[0]}.png",
    )
    plt.savefig(out_png, dpi=150)
    plt.show()
    print(f"2D plot saved to {out_png}")


def plot_3d(data, filepath):
    n = data.shape[0]
    x = np.linspace(0, 1, n)
    y = np.linspace(0, 1, n)
    X, Y = np.meshgrid(x, y)
    fig = plt.figure(figsize=(10, 7))
    ax = fig.add_subplot(111, projection="3d")
    surf = ax.plot_surface(X, Y, data, cmap="jet", linewidth=0, antialiased=True)
    fig.colorbar(surf, shrink=0.5, aspect=5)
    ax.set_title("3D поверхность решения")
    ax.set_xlabel("x")
    ax.set_ylabel("y")
    ax.set_zlabel("u(x,y)")
    out_png = os.path.join(
        os.path.dirname(filepath),
        f"plot3d_{os.path.splitext(os.path.basename(filepath))[0]}.png",
    )
    plt.savefig(out_png, dpi=150)
    plt.show()
    print(f"3D plot saved to {out_png}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("path", nargs="?", default="solution.txt")
    parser.add_argument("--3d", dest="use_3d", action="store_true")
    args = parser.parse_args()

    if os.path.isdir(args.path):
        candidates = sorted(glob.glob(os.path.join(args.path, "solution*.txt")))
        if not candidates:
            print(f"No solution*.txt found in {args.path}")
            sys.exit(1)
        filepath = candidates[0]
    else:
        filepath = args.path
        if not os.path.isfile(filepath):
            print(f"File {filepath} not found")
            sys.exit(1)

    data = np.loadtxt(filepath)
    if args.use_3d:
        plot_3d(data, filepath)
    else:
        plot_2d(data, filepath)
