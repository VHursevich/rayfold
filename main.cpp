#include "scene.hpp"
#include <charconv>
#include <iostream>
#include <string_view>

int main(int argc, char **argv) {
  int width = 960;
  if (argc > 1) {
    std::string_view s(argv[1]);
    auto end = s.data() + s.size();
    auto result = std::from_chars(s.data(), end, width);
    if (argc > 2 || result.ec != std::errc{} || result.ptr != end ||
        width < 32 || width > 3840) {
      std::cerr << "usage: rayfold [width from 32 to 3840]\n";
      return 2;
    }
  }
  int height = width / 2;
  std::cout << "P6\n" << width << " " << height << "\n255\n";
  Vec eye{0, 2.4, 8}, forward = Vec{0, -.17, -1}.unit(),
                      up{0, -forward.z, forward.y};
  for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++) {
      Vec pixel{};
      for (double dy : {.25, .75})
        for (double dx : {.25, .75}) {
          double u = (x + dx - width * .5) / width;
          double v = (height * .5 - y - dy) / width;
          auto dir = (forward + Vec{u, 0, 0} + up * v).unit();
          pixel = pixel + trace({eye, dir}, 3) * .25;
        }
      for (double c : {pixel.x, pixel.y, pixel.z}) {
        auto byte = static_cast<unsigned char>(
            255 * std::sqrt(std::clamp(c, 0., 1.)) + .5);
        std::cout.write(reinterpret_cast<const char *>(&byte), 1);
      }
    }
  return std::cout ? 0 : 1;
}
