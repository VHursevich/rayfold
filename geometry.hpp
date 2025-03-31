#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

constexpr double epsilon = 1e-6;
constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double pi = 3.14159265358979323846;

struct Vec {
  double x = 0, y = 0, z = 0;
  double operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator*(double k) const { return {x * k, y * k, z * k}; }
  Vec operator*(Vec b) const { return {x * b.x, y * b.y, z * b.z}; }
  double dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
  Vec cross(Vec b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
  Vec unit() const {
    double d = length();
    if (d == 0 || !std::isfinite(d))
      throw std::invalid_argument("invalid direction");
    return *this * (1 / d);
  }
};
inline Vec reflect(Vec d, Vec n) { return d - n * (2 * d.dot(n)); }
struct Ray {
  Vec origin, dir;
  Vec at(double d) const { return origin + dir * d; }
};
struct Box {
  Vec lo{infinity, infinity, infinity}, hi{-infinity, -infinity, -infinity};
  void add(Vec p) {
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
  void merge(const Box &other) {
    add(other.lo);
    add(other.hi);
  }
  double entry(const Ray &r, double max_t) const {
    double a = epsilon, b = max_t;
    for (int axis = 0; axis < 3; ++axis) {
      double d = r.dir[axis], o = r.origin[axis];
      if (d == 0) {
        if (o < lo[axis] || o > hi[axis])
          return infinity;
        continue;
      }
      double u = (lo[axis] - o) / d, v = (hi[axis] - o) / d;
      if (d < 0)
        std::swap(u, v);
      a = std::max(a, u);
      b = std::min(b, v);
      if (a > b)
        return infinity;
    }
    return a;
  }
};

struct Hit {
  double t = infinity;
  Vec normal{};
  int material = -1;
};
struct Primitive {
  Vec a, b, c;
  double radius;
  int material;
  static Primitive sphere(Vec center, double r, int m) {
    if (!(r > epsilon))
      throw std::invalid_argument("sphere radius must be positive");
    return {center, {}, {}, r, m};
  }
  static Primitive triangle(Vec a, Vec b, Vec c, int m) {
    Vec u = b - a, v = c - a;
    if (u.cross(v).length() < 1e-12)
      throw std::invalid_argument("degenerate triangle");
    return {a, u, v, 0, m};
  }
  Box bounds() const {
    if (radius > 0) {
      Vec d{radius, radius, radius};
      return {a - d, a + d};
    }
    Box result;
    result.add(a);
    result.add(a + b);
    result.add(a + c);
    return result;
  }
  Vec center() const { return radius > 0 ? a : a + (b + c) * (1. / 3); }
  // Only shorten an existing hit. Ray direction must be normalized.
  bool intersect(const Ray &ray, Hit &h) const {
    Vec offset = ray.origin - a;
    double t;
    Vec n;
    if (radius > 0) {
      double p = offset.dot(ray.dir),
             d = p * p - offset.dot(offset) + radius * radius;
      if (d < 0)
        return false;
      double root = std::sqrt(d);
      t = -p - root;
      if (t <= epsilon)
        t = -p + root;
      if (t <= epsilon || t >= h.t)
        return false;
      n = (ray.at(t) - a) * (1 / radius);
    } else {
      // Barycentric coordinates in the two edge vectors b,c.
      Vec direction = ray.dir.cross(c);
      double det = b.dot(direction);
      if (std::abs(det) < 1e-13)
        return false;
      double u = offset.dot(direction) / det;
      if (u < 0 || u > 1)
        return false;
      Vec q = offset.cross(b);
      double v = ray.dir.dot(q) / det;
      if (v < 0 || u + v > 1)
        return false;
      t = c.dot(q) / det;
      if (t <= epsilon || t >= h.t)
        return false;
      n = b.cross(c).unit();
    }
    if (n.dot(ray.dir) > 0)
      n = n * (-1);
    h = {t, n, material};
    return true;
  }
};
