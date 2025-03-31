#pragma once
#include "geometry.hpp"
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

struct Material {
  Vec color;
  double mirror;
};
struct Emitter {
  Vec position, color;
  double side;
};
struct Camera {
  Vec eye{0, 2.4, 8}, target{0, 1.04, 0};
  double fov = 53.130102, aperture = 0;
};
struct Scene {
  Camera camera;
  std::vector<Primitive> objects;
  std::vector<Material> materials;
  std::vector<Emitter> lights;
  Vec sky{.065, .18, .39}, horizon{.95, .72, .57};
  double ambient = .25;
  int floor = -1, alternate = -1;
  double tile = 1;
};
inline Scene classic() {
  Scene s;
  s.materials = {{{.23, .34, .49}, .14}, {{.13, .20, .32}, .14},
                 {{.09, .54, .67}, .22}, {{.96, .24, .12}, .17},
                 {{.9, .92, 1}, .91},    {{1, .62, .11}, .2},
                 {{.07, .58, .54}, .22}, {{.97, .48, .14}, .27}};
  s.floor = 0;
  s.alternate = 1;
  s.objects = {Primitive::sphere({-1.42, 1.02, .3}, 1.02, 2),
               Primitive::sphere({.5, 1.32, -1.7}, 1.32, 3),
               Primitive::sphere({1.25, .77, 1.12}, .77, 4),
               Primitive::sphere({-.31, .43, 1.96}, .43, 5),
               Primitive::sphere({2.9, .47, .35}, .47, 6),
               Primitive::sphere({-3.1, .52, -1.4}, .52, 7)};
  s.lights.push_back({{-3.92, 7, 4.08}, {1.08, 1.08, 1.08}, 2.7});
  return s;
}

class Fields {
  std::istringstream in;

public:
  explicit Fields(const std::string &line)
      : in(line.substr(0, line.find('#'))) {}
  std::string token() {
    std::string value;
    in >> value;
    return value;
  }
  double number() {
    double v;
    if (!(in >> v) || !std::isfinite(v) || std::abs(v) > 1e5)
      throw std::invalid_argument("expected finite number in [-100000,100000]");
    return v;
  }
  Vec vec() { return {number(), number(), number()}; }
  Vec rgb() {
    auto c = vec();
    if (std::min({c.x, c.y, c.z}) < 0)
      throw std::invalid_argument("negative color");
    return c;
  }
  void finish() {
    if (!token().empty())
      throw std::invalid_argument("unexpected extra fields");
  }
};

// OBJ vertex references are one-based, or relative to the vertices read so far.
inline size_t vertex_index(const std::string &ref, size_t seen) {
  auto text = ref.substr(0, ref.find('/'));
  size_t used = 0;
  long long n = std::stoll(text, &used);
  if (used != text.size() || n == 0 || n > static_cast<long long>(seen) ||
      n < -static_cast<long long>(seen))
    throw std::invalid_argument("invalid vertex reference");
  return n > 0 ? static_cast<size_t>(n - 1) : seen - static_cast<size_t>(-n);
}

template <class Consumer>
void read_lines(const std::filesystem::path &path, Consumer handle) {
  std::ifstream input(path);
  if (!input)
    throw std::runtime_error("cannot open " + path.string());
  size_t n = 0;
  for (std::string line; std::getline(input, line);) {
    ++n;
    try {
      Fields fields(line);
      auto command = fields.token();
      if (!command.empty())
        handle(command, fields);
    } catch (const std::exception &e) {
      throw std::runtime_error(path.string() + ":" + std::to_string(n) + ": " +
                               e.what());
    }
  }
  if (!input.eof())
    throw std::runtime_error("read failed");
}

inline void load_obj(Scene &scene, const std::filesystem::path &path,
                     int material) {
  std::vector<Vec> vertices;
  auto start = scene.objects.size();
  read_lines(path, [&](std::string op, Fields &f) {
    if (op == "v") {
      vertices.push_back(f.vec());
      f.finish();
    } else if (op == "f") {
      auto a = vertices.at(vertex_index(f.token(), vertices.size()));
      auto b = vertices.at(vertex_index(f.token(), vertices.size()));
      auto c = vertices.at(vertex_index(f.token(), vertices.size()));
      scene.objects.push_back(Primitive::triangle(a, b, c, material));
      for (auto ref = f.token(); !ref.empty(); ref = f.token()) {
        b = c;
        c = vertices.at(vertex_index(ref, vertices.size()));
        scene.objects.push_back(Primitive::triangle(a, b, c, material));
      }
    } else if (op != "vn" && op != "vt" && op != "s" && op != "o" &&
               op != "g" && op != "usemtl" && op != "mtllib")
      throw std::invalid_argument("unsupported OBJ directive " + op);
  });
  if (start == scene.objects.size())
    throw std::invalid_argument("mesh has no faces");
}

inline Scene read_scene(const std::filesystem::path &path) {
  Scene s;
  std::map<std::string, int> ids;
  read_lines(path, [&](const std::string &op, Fields &f) {
    auto mat = [&]() {
      auto name = f.token();
      if (!ids.count(name))
        throw std::invalid_argument("unknown material " + name);
      return ids.at(name);
    };
    if (op == "camera") {
      auto &c = s.camera;
      c.eye = f.vec();
      c.target = f.vec();
      c.fov = f.number();
      c.aperture = f.number();
      if (c.fov <= 0 || c.fov >= 175 || c.aperture < 0 ||
          (c.target - c.eye).length() < epsilon)
        throw std::invalid_argument("invalid camera");
    } else if (op == "paint") {
      auto name = f.token();
      auto color = f.rgb();
      auto k = f.number();
      if (name.empty() || ids.count(name) || k < 0 || k > 1)
        throw std::invalid_argument("invalid or duplicate paint");
      ids[name] = static_cast<int>(s.materials.size());
      s.materials.push_back({color, k});
    } else if (op == "floor") {
      s.floor = mat();
      s.alternate = mat();
      s.tile = f.number();
      if (s.tile < epsilon)
        throw std::invalid_argument("invalid tile size");
    } else if (op == "sky") {
      s.sky = f.rgb();
      s.horizon = f.rgb();
      s.ambient = f.number();
      if (s.ambient < 0)
        throw std::invalid_argument("invalid ambient");
    } else if (op == "lamp") {
      Emitter lamp{f.vec(), f.rgb(), f.number()};
      if (lamp.side < 0)
        throw std::invalid_argument("negative emitter size");
      s.lights.push_back(lamp);
    } else if (op == "sphere") {
      int m = mat();
      auto center = f.vec();
      s.objects.push_back(Primitive::sphere(center, f.number(), m));
    } else if (op == "mesh") {
      int m = mat();
      auto file = f.token();
      if (file.empty())
        throw std::invalid_argument("missing OBJ path");
      load_obj(s, path.parent_path() / file, m);
    } else
      throw std::invalid_argument("unknown directive " + op);
    f.finish();
  });
  if (s.objects.empty() && s.floor < 0)
    throw std::invalid_argument("no geometry");
  return s;
}
