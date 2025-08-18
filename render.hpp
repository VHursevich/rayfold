#pragma once
#include "bvh.hpp"
#include "scene.hpp"
#include <atomic>
#include <cstdint>
#include <thread>

struct Settings {
  int width = 960, samples = 4, depth = 3, jobs = 1;
  enum Pass { beauty, normal, distance, albedo } pass = beauty, left = beauty;
  int columns = 0;
};

// Every pixel has a private stream. Rendering order never enters the seed.
struct Sampler {
  uint64_t state;
  double next() {
    uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return double((z ^ (z >> 31)) >> 11) * 0x1p-53;
  }
  Vec disk() {
    auto radius = std::sqrt(next()), a = 2 * pi * next();
    return {radius * std::cos(a), radius * std::sin(a), 0};
  }
};

struct Lens {
  Vec eye, aim, right, up;
  double span, aperture, focus;
  explicit Lens(Camera c)
      : eye(c.eye), aim(c.target - c.eye), aperture(c.aperture),
        focus(aim.length()) {
    auto forward = aim.unit();
    right =
        forward.cross(std::abs(forward.y) > .999 ? Vec{0, 0, -1} : Vec{0, 1, 0})
            .unit();
    up = right.cross(forward);
    span = 2 * focus * std::tan(pi * c.fov / 360);
  }
  Ray ray(double u, double v, Sampler &samples) const {
    Vec pixel = aim + (right * u + up * v) * span;
    auto d = aperture > 0 ? samples.disk() : Vec{};
    Vec offset = (right * d.x + up * d.y) * aperture;
    return {eye + offset, (pixel - offset).unit()};
  }
};

class World {
  Scene scene;
  Hierarchy tree;

public:
  Lens lens;
  explicit World(Scene s)
      : scene(std::move(s)), tree(std::move(scene.objects)),
        lens(scene.camera) {}
  bool closest(const Ray &r, Hit &h, bool any = false) const {
    bool found = tree.intersect(r, h, any);
    if (any && found)
      return true;
    if (scene.floor >= 0 && std::abs(r.dir.y) > epsilon) {
      double t = -r.origin.y / r.dir.y;
      if (t > epsilon && t < h.t) {
        auto p = r.at(t);
        bool odd = std::fmod(std::abs(std::floor(p.x / scene.tile) +
                                      std::floor(p.z / scene.tile)),
                             2) >= 1;
        h = {t,
             {0, r.dir.y < 0 ? 1. : -1., 0},
             odd ? scene.alternate : scene.floor};
        return true;
      }
    }
    return found;
  }
  Vec trace(const Ray &ray, Sampler &rng, int depth,
            Settings::Pass pass) const {
    Hit h;
    if (!closest(ray, h)) {
      if (pass != Settings::beauty)
        return {};
      double k = std::sqrt(std::max(0., ray.dir.y));
      return scene.horizon * (1 - k) + scene.sky * k;
    }
    const auto &paint = scene.materials[h.material];
    Vec n = h.normal;
    if (pass == Settings::normal)
      return (n + Vec{1, 1, 1}) * .5;
    if (pass == Settings::albedo)
      return paint.color;
    if (pass == Settings::distance)
      return Vec{1, 1, 1} * (1 / (1 + h.t / lens.focus));
    Vec p = ray.at(h.t) + n * epsilon;
    Vec reflected = reflect(ray.dir, n);
    Vec light = paint.color * (scene.ambient * (.65 + .35 * n.y));
    for (auto &lamp : scene.lights) {
      Vec offset{rng.next() - .5, 0, rng.next() - .5};
      Vec delta = lamp.position + offset * lamp.side - p;
      auto d = delta.length();
      if (d < epsilon)
        continue;
      auto l = delta * (1 / d);
      double nl = n.dot(l);
      if (nl <= 0)
        continue;
      Hit blocker{d - epsilon};
      if (closest({p, l}, blocker, true))
        continue;
      double spec = std::pow(std::max(0., l.dot(reflected)), 100);
      light =
          light + (paint.color * nl + Vec{spec, spec, spec} * .65) * lamp.color;
    }
    if (depth > 0 && paint.mirror > 0) {
      auto bounce = trace({p, reflected}, rng, depth - 1, pass);
      light = light * (1 - paint.mirror) + bounce * paint.mirror;
    }
    double mist = 1 - std::exp(-std::max(0., h.t - lens.focus * 1.35) * .065);
    return light * (1 - mist) + scene.horizon * mist;
  }
};

inline std::vector<unsigned char> render(const World &world, Settings s) {
  const int w = s.width, h = w / 2;
  std::vector<unsigned char> pixels(size_t(w) * h * 3);
  std::atomic<int> row = 0;
  auto scan = [&]() {
    for (int y = row.fetch_add(1); y < h; y = row.fetch_add(1))
      for (int x = 0; x < w; ++x) {
        const auto index = size_t(y) * w + x;
        Sampler rng{index};
        const auto pass = x < s.columns ? s.left : s.pass;
        Vec light{};
        for (int k = 0; k < s.samples; ++k) {
          // Stratify one axis. Sampling the lens and light independently avoids
          // locking shadow structure to subpixel coordinates.
          double u = (x + (k + rng.next()) / s.samples - w * .5) / w;
          double v = (h * .5 - y - rng.next()) / w;
          light = light +
                  world.trace(world.lens.ray(u, v, rng), rng, s.depth, pass);
        }
        for (int channel = 0; channel < 3; ++channel) {
          double v = std::clamp(light[channel] / s.samples, 0., 1.);
          if (pass == Settings::beauty || pass == Settings::albedo)
            v = std::sqrt(v);
          pixels[index * 3 + channel] =
              static_cast<unsigned char>(255 * v + .5);
        }
      }
  };
  std::vector<std::thread> pool;
  try {
    for (int i = 1; i < s.jobs; ++i)
      pool.emplace_back(scan);
  } catch (...) {
    for (auto &worker : pool)
      worker.join();
    throw;
  }
  scan();
  for (auto &worker : pool)
    worker.join();
  return pixels;
}
