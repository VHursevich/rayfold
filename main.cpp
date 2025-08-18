#include "render.hpp"
#include <charconv>
#include <iostream>
#include <string_view>

int integer(std::string_view s, int lo, int hi) {
  int n = 0;
  auto end = s.data() + s.size();
  auto result = std::from_chars(s.data(), end, n);
  if (result.ec != std::errc{} || result.ptr != end || n < lo || n > hi)
    throw std::invalid_argument("expected an integer between " +
                                std::to_string(lo) + " and " +
                                std::to_string(hi));
  return n;
}
int main(int argc, char **argv) {
  try {
    Settings s;
    std::string file;
    for (int i = 1; i < argc; ++i) {
      std::string arg = argv[i];
      if (arg == "--help") {
        std::cout << "rayfold [width] [--scene file] [--samples N] [--depth N] "
                     "[--jobs N]\n"
                     "        [--pass beauty|normal|distance|albedo] [--left "
                     "pass columns] > frame.ppm\n";
        return 0;
      }
      if (i == 1 && arg.rfind("--", 0) != 0) {
        s.width = integer(arg, 32, 3840);
        continue;
      }
      if (++i == argc)
        throw std::invalid_argument("missing value for " + arg);
      std::string val = argv[i];
      if (arg == "--samples")
        s.samples = integer(val, 1, 1024);
      else if (arg == "--depth")
        s.depth = integer(val, 0, 10);
      else if (arg == "--jobs")
        s.jobs = integer(val, 1, 32);
      else if (arg == "--scene") {
        if (val.empty())
          throw std::invalid_argument("empty path");
        file = val;
      } else if (arg == "--pass" || arg == "--left") {
        auto &pass = arg == "--pass" ? s.pass : s.left;
        if (val == "normal")
          pass = Settings::normal;
        else if (val == "distance")
          pass = Settings::distance;
        else if (val == "albedo")
          pass = Settings::albedo;
        else if (val == "beauty")
          pass = Settings::beauty;
        else
          throw std::invalid_argument("unknown pass " + val);
        if (arg == "--left") {
          if (++i == argc)
            throw std::invalid_argument("missing comparison width");
          s.columns = integer(argv[i], 0, s.width);
        }
      } else
        throw std::invalid_argument("unknown option " + arg);
    }
    World world(file.empty() ? classic() : read_scene(file));
    auto pixels = render(world, s);
    std::cout << "P6\n" << s.width << ' ' << s.width / 2 << "\n255\n";
    std::cout.write(reinterpret_cast<const char *>(pixels.data()),
                    pixels.size());
    return std::cout ? 0 : 1;
  } catch (const std::exception &e) {
    std::cerr << "rayfold: " << e.what() << '\n';
    return 2;
  }
}
