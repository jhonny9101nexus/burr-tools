/* BurrTools -- the digits of the Kanel number as rectangles.
 *
 * The digits are our own polygons (seven bars per digit), so nothing here
 * depends on a font, on FLTK or on OpenGL, and the geometry can be tested
 * without a window. kanellabel.h draws them.
 *
 * Local frame: the label lies in the plane z = 0 and faces +z (towards the
 * viewer). +x is the reading direction, +y is "up". The text is centred on
 * the origin and fits in the box [-0.5, 0.5] x [-0.5, 0.5].
 *
 * A 6 carries a short bar underneath. Seen upside down a 9 is a 6, and a number
 * such as 911 would read as 116; a real 6 always has its bar below it, so the
 * two cannot be mistaken. A 9 has none.
 */
#ifndef __KANELGLYPHS_H__
#define __KANELGLYPHS_H__

#include <vector>

struct kanelQuad_t {
  float x0, y0, x1, y1;   /* an axis-aligned rectangle, x0 < x1 and y0 < y1 */
};

/* The rectangles that make up the digits of "number" (0 .. 99999), in the
 * local frame above. Empty when the number is negative or has more than five
 * digits. */
std::vector<kanelQuad_t> kanelLabelQuads(int number);

/* True when the label should be drawn light (the piece colour is dark),
 * false when it should be drawn dark. Colour channels in 0 .. 1. */
/* The thinnest stroke of the digits of "number", in the local frame above (so, times
 * the size of the label, in cells). 0 when there are no digits. */
double kanelThinnestStroke(int number);

bool kanelLabelIsLight(float pieceR, float pieceG, float pieceB);

#endif
