"""Generate a closed trefoil tube in OBJ coordinates for bronze.rf."""

from argparse import ArgumentParser
from math import cos, sin, sqrt, tau


def norm(v):
    scale = sqrt(sum(x * x for x in v))
    return tuple(x / scale for x in v)


def cross(u, v):
    x, y, z = u
    a, b, c = v
    return y * c - z * b, z * a - x * c, x * b - y * a


def ring(t, sides):
    center = (sin(t) + 2 * sin(2 * t), 3.43 + cos(t) - 2 * cos(2 * t), -sin(3 * t))
    tangent = norm((cos(t) + 4 * cos(2 * t), -sin(t) + 4 * sin(2 * t), -3 * cos(3 * t)))
    normal = norm(cross(tangent, (0, 0, 1)))
    binormal = cross(tangent, normal)
    for k in range(sides):
        a = k * tau / sides
        yield [
            x + 0.43 * (u * cos(a) + v * sin(a))
            for x, u, v in zip(center, normal, binormal)
        ]


def mesh(n, sides):
    if n < 20 or sides < 3:
        raise ValueError("use at least 20 sections and 3 sides")
    for j in range(n):
        for p in ring(tau * (j + 0.5) / n, sides):
            yield "v " + " ".join(f"{v:.8f}" for v in p)
    for j in range(n):
        for k in range(sides):
            a = j * sides + 1
            b = (j + 1) % n * sides + 1
            m = (k + 1) % sides
            yield f"f {a + k} {a + m} {b + m} {b + k}"


if __name__ == "__main__":
    p = ArgumentParser(description=__doc__)
    p.add_argument("--sections", type=int, default=200)
    p.add_argument("--sides", type=int, default=40)
    args = p.parse_args()
    for line in mesh(args.sections, args.sides):
        print(line)
