#pragma once
#include <algorithm>
#include <array>
#include <cmath>

struct Vec {
  double x, y, z;
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator*(double k) const { return {x * k, y * k, z * k}; }
  Vec operator*(Vec b) const { return {x * b.x, y * b.y, z * b.z}; }
  double dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
  Vec unit() const { return *this * (1 / std::sqrt(dot(*this))); }
};
struct Ray {
  Vec origin, dir;
};
struct Sphere {
  Vec center;
  double radius;
  Vec color;
  double gloss;
};
constexpr double epsilon = 0.0001;
constexpr double far_clip = 1e6;
constexpr Sphere objects[] = {
    {{-1.42, 1.02, 0.3}, 1.02, {0.09, 0.54, 0.67}, 0.22},
    {{0.5, 1.32, -1.7}, 1.32, {0.96, 0.24, 0.12}, 0.17},
    {{1.25, 0.77, 1.12}, 0.77, {0.9, 0.92, 1}, 0.91},
    {{-0.31, 0.43, 1.96}, 0.43, {1, 0.62, 0.11}, 0.2},
    {{2.9, 0.47, 0.35}, 0.47, {0.07, 0.58, 0.54}, 0.22},
    {{-3.1, 0.52, -1.4}, 0.52, {0.97, 0.48, 0.14}, 0.27}};

// The direction has unit length, so the quadratic's leading coefficient is one.
inline double hit(Ray ray, const Sphere &s) {
  Vec u = ray.origin - s.center;
  double b = u.dot(ray.dir), d = b * b - u.dot(u) + s.radius * s.radius;
  if (d < 0)
    return far_clip;
  double a = -b - std::sqrt(d), c = -b + std::sqrt(d);
  return a > epsilon ? a : (c > epsilon ? c : far_clip);
}

inline Vec reflect(Vec d, Vec n) { return d - n * (2 * d.dot(n)); }

inline Vec trace(Ray ray, int depth) {
  double t = far_clip;
  const Sphere *surface = nullptr;
  for (const auto &s : objects) {
    double dist = hit(ray, s);
    if (dist < t) {
      surface = &s;
      t = dist;
    }
  }
  if (ray.dir.y < -epsilon) {
    double ground = -ray.origin.y / ray.dir.y;
    if (ground > epsilon && ground < t) {
      surface = nullptr;
      t = ground;
    }
  }
  if (t == far_clip) {
    double k = std::sqrt(std::max(0., ray.dir.y));
    return Vec{0.95, 0.72, 0.57} * (1 - k) + Vec{0.065, 0.18, 0.39} * k;
  }

  Vec p = ray.origin + ray.dir * t;
  Vec n = surface ? (p - surface->center).unit() : Vec{0, 1, 0};
  bool pale = std::fmod(std::abs(std::floor(p.x) + std::floor(p.z)), 2.) < 1;
  Vec color = surface ? surface->color
                      : (pale ? Vec{0.23, 0.34, 0.49} : Vec{0.13, 0.20, 0.32});
  double gloss = surface ? surface->gloss : 0.14;
  Vec start = p + n * epsilon;
  Vec bounce = reflect(ray.dir, n);
  Vec light = color * (0.1 + 0.07 * (n.y + 1));
  // Integrate a square emitter using a regular set of visibility samples.
  constexpr int side = 5;
  for (int i = 0; i < side; i++)
    for (int j = 0; j < side; j++) {
      Vec to_light = Vec{-5 + i * .54, 7, 3 + j * .54} - start;
      Vec l = to_light.unit();
      double diffuse = n.dot(l);
      if (diffuse <= 0)
        continue;
      bool shadow = false;
      for (const auto &s : objects) {
        if (hit({start, l}, s) < std::sqrt(to_light.dot(to_light))) {
          shadow = true;
          break;
        }
      }
      if (shadow)
        continue;
      double highlight = std::pow(std::max(0., bounce.dot(l)), 100);
      light = light + (color * diffuse + Vec{1, .96, .93} * highlight) *
                          (1.08 / (side * side));
    }
  if (depth > 0)
    light = light * (1 - gloss) + trace({start, bounce}, depth - 1) * gloss;
  double fog = 1 - std::exp(-std::max(0., t - 11) * .065);
  return light * (1 - fog) + Vec{.95, .72, .57} * fog;
}
