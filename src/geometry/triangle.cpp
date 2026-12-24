#include "geometry/triangle.h"

Triangle::Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material)
    : _a(a), _b(b), _c(c), _normal((b - a).cross(c - a).normalised()), _material(material) {}

// The geometric solution: intersect the triangle's plane, then check the hit point
// is on the inner side of each edge (Scratchapixel, "Ray-Triangle Intersection").
std::optional<Hit> Triangle::hit(const Ray& ray) const {
    double nDotD = _normal.dot(ray.direction());
    if (nDotD == 0.0) {
        return std::nullopt;
    }

    double t = _normal.dot(_a - ray.origin()) / nDotD;
    if (t <= 0.0) {
        return std::nullopt;
    }

    Vector point = ray.at(t);

    Vector edgeAB = _b - _a;
    Vector edgeBC = _c - _b;
    Vector edgeCA = _a - _c;
    if (_normal.dot(edgeAB.cross(point - _a)) < 0.0 || _normal.dot(edgeBC.cross(point - _b)) < 0.0 ||
        _normal.dot(edgeCA.cross(point - _c)) < 0.0) {
        return std::nullopt;
    }

    // Seen from behind, the triangle is lit from behind: its normal always faces the ray.
    Vector normal = nDotD > 0.0 ? -1.0 * _normal : _normal;
    return Hit{t, point, normal, _material};
}
