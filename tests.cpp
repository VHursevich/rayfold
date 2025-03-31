#include "render.hpp"
#include <cassert>
#include <iostream>

void geometry() {
  auto s = Primitive::sphere({}, 1, 7);
  Hit h;
  assert(s.intersect({{0, 0, -4}, {0, 0, 1}}, h));
  assert(h.material == 7 && h.t == 3 && h.normal.z == -1);
  assert(!s.intersect({{0, 0, -4}, {0, 0, 1}}, h));
  assert(s.intersect({{}, {0, 0, 1}}, h));
  assert(h.t == 1 && h.normal.z == -1);
  assert(!s.intersect({{0, 1, -1}, {0, 0, 1}}, h)); // exactly at cutoff
  h.t = 2;
  assert(s.intersect({{0, 1, -1}, {0, 0, 1}}, h));
  assert(h.t == 1);

  auto tri = Primitive::triangle({1, 0, 0}, {0, 1, 0}, {0, 0, 0}, 5);
  h.t = infinity;
  assert(!tri.intersect({{.7, .7, 1}, {0, 0, -1}}, h));
  assert(!tri.intersect({{0, 0, 1}, {0, 1, 0}}, h));
  assert(tri.intersect({{.2, .3, -1}, {0, 0, 1}}, h));
  assert(h.normal.z == -1);
  assert(tri.bounds().entry({{0, 0, 1}, {0, 0, -1}}, 3) == 1);
  assert(tri.bounds().entry({{1.1, 0, 1}, {0, 0, -1}}, 3) == infinity);
}

void compare_bvh() {
  Sampler rng{428};
  auto point = [&]() {
    return Vec{rng.next() - .5, rng.next() - .5, rng.next() - .5} * 12;
  };
  std::vector<Primitive> shapes;
  for (int i = 0; i < 120; ++i) {
    auto a = point(), b = point(), c = point();
    shapes.push_back(i % 2 ? Primitive::triangle(a, a + b * .2, a + c * .2, i)
                           : Primitive::sphere(a, .1 + rng.next(), i));
  }
  Hierarchy tree(shapes);
  assert(tree.size() == shapes.size());
  for (int i = 0; i < 8000; ++i) {
    Ray ray{point(), point().unit()};
    if (i % 3 == 0)
      ray.dir = {1, 0, 0};
    Hit best{i % 2 ? infinity : rng.next() * 5};
    Hit brute = best, shadow = best;
    bool found = false;
    for (auto &p : shapes)
      found = p.intersect(ray, brute) || found;
    assert(found == tree.intersect(ray, best, false));
    assert(found == tree.intersect(ray, shadow, true));
    assert(best.t == brute.t && best.material == brute.material);
  }
}

void thin_lens() {
  Sampler rng{21};
  Camera c{{0, 4, 0}, {0, 0, 0}, 75, .3};
  Lens lens(c);
  for (int i = 0; i < 100; ++i) {
    auto r = lens.ray(0, 0, rng);
    assert((r.origin - c.eye).length() <= c.aperture);
    assert(r.at(-4 / r.dir.y).length() < 1e-10);
  }
}
int main() {
  geometry();
  compare_bvh();
  thin_lens();
  std::cout << "Geometry, lens and 8000 BVH comparisons passed\n";
}
