#pragma once
#include "geometry.hpp"
#include <utility>

// Nodes hold indices instead of pointers so growing the vector during the
// recursive build cannot invalidate children.
class Hierarchy {
  struct Node {
    Box box;
    size_t from = 0, to = 0, left = 0, right = 0;
  };
  std::vector<Primitive> objects;
  std::vector<Node> nodes;
  size_t build(size_t first, size_t end) {
    auto id = nodes.size();
    nodes.emplace_back();
    Box bounds, centers;
    for (size_t i = first; i < end; ++i) {
      bounds.merge(objects[i].bounds());
      centers.add(objects[i].center());
    }
    nodes[id].box = bounds;
    if (end - first <= 4) {
      nodes[id].from = first;
      nodes[id].to = end;
      return id;
    }
    Vec extent = centers.hi - centers.lo;
    int axis = extent.x > extent.y ? 0 : 1;
    if (extent.z > extent[axis])
      axis = 2;
    size_t mid = first + (end - first) / 2;
    std::nth_element(objects.begin() + first, objects.begin() + mid,
                     objects.begin() + end,
                     [axis](const Primitive &a, const Primitive &b) {
                       return a.center()[axis] < b.center()[axis];
                     });
    auto l = build(first, mid);
    auto r = build(mid, end);
    nodes[id].left = l;
    nodes[id].right = r;
    return id;
  }
  bool visit(size_t id, const Ray &ray, Hit &best, bool any) const {
    const Node &n = nodes[id];
    if (n.to > n.from) {
      bool found = false;
      for (size_t i = n.from; i < n.to; ++i) {
        if (objects[i].intersect(ray, best)) {
          if (any)
            return true;
          found = true;
        }
      }
      return found;
    }
    auto l = n.left, r = n.right;
    double near = nodes[l].box.entry(ray, best.t),
           far = nodes[r].box.entry(ray, best.t);
    if (far < near) {
      std::swap(l, r);
      std::swap(near, far);
    }
    bool hit = near < best.t && visit(l, ray, best, any);
    if (hit && any)
      return true;
    if (far < best.t)
      hit = visit(r, ray, best, any) || hit;
    return hit;
  }

public:
  explicit Hierarchy(std::vector<Primitive> items) : objects(std::move(items)) {
    if (!objects.empty())
      build(0, objects.size());
  }
  bool intersect(const Ray &ray, Hit &h, bool any = false) const {
    if (nodes.empty() || nodes[0].box.entry(ray, h.t) == infinity)
      return false;
    return visit(0, ray, h, any);
  }
  size_t size() const { return objects.size(); }
};
