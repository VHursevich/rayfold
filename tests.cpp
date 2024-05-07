#include "scene.hpp"
#include <cassert>
int main() {
  Sphere s{{0, 0, 0}, 1, {1, 1, 1}, 0};
  assert(hit({{0, 0, 3}, {0, 0, -1}}, s) == 2);
  assert(hit({{0, 0, 0}, {1, 0, 0}}, s) == 1);
  assert(hit({{1, 0, 3}, {0, 0, -1}}, s) == 3);
  assert(hit({{0, 0, 3}, {0, 0, 1}}, s) == far_clip);
  assert(hit({{0, 0, 1}, {0, 0, 1}}, s) == far_clip);
  Vec d = Vec{1, -2, 3}.unit();
  Vec bounce = reflect(d, {0, 1, 0});
  assert(std::abs(bounce.dot(bounce) - 1) < 1e-10);
  assert(bounce.y == -d.y);
  for (int i = -20; i <= 20; i++) {
    Vec c = trace({{0, 2, 8}, Vec{i * .02, -.2, -1}.unit()}, 3);
    assert(std::isfinite(c.x + c.y + c.z));
  }
}
