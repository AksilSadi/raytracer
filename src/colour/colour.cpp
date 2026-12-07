#include "colour/colour.h"

Colour::Colour(double r, double g, double b)
    : _r(r), _g(g), _b(b) {}

double Colour::r() const {
    return _r;
}

double Colour::g() const {
    return _g;
}

double Colour::b() const {
    return _b;
}

Colour operator+(const Colour& left, const Colour& right) {
    return Colour(left.r() + right.r(), left.g() + right.g(), left.b() + right.b());
}

Colour operator*(double t, const Colour& colour) {
    return Colour(t * colour.r(), t * colour.g(), t * colour.b());
}
