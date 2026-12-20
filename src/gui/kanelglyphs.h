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
 * A 6 and a 9 carry a short bar underneath. Seen upside down a 6 is a 9, and
 * a number such as 911 would read as 116; the bar always stays below the digit
 * it belongs to, so the two cannot be mistaken.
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
bool kanelLabelIsLight(float pieceR, float pieceG, float pieceB);

#endif
