#include "colour/colour.h"

#include <algorithm>

Colour::Colour(double r, double g, double b) : _r(r), _g(g), _b(b) {}

double Colour::r() const { return _r; }
double Colour::g() const { return _g; }
double Colour::b() const { return _b; }

Colour operator*(double t, const Colour& colour) {
    return Colour(t * colour.r(), t * colour.g(), t * colour.b());
}

unsigned char colourToByte(double component) {
    double clamped = std::min(std::max(component, 0.0), 1.0);
    return static_cast<unsigned char>(clamped * 255);
}
