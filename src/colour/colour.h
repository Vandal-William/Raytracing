#pragma once

class Colour {
  public:
    Colour(double r, double g, double b);

    double r() const;
    double g() const;
    double b() const;

  private:
    double _r;
    double _g;
    double _b;
};

Colour operator*(double t, const Colour& colour);

// One component as a byte from 0 to 255, by the rule of RFC part 02, section 2.3.
unsigned char colourToByte(double component);
