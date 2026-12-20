/* BurrTools -- the Kanel number drawn as digits on the end face of a bar.
 *
 * The digits are our own polygons (seven bars per digit), so nothing here
 * depends on a font or on FLTK text drawing. The geometry is kept apart from
 * the OpenGL calls so it can be checked without a window.
 *
 * Local frame: the label lies in the plane z = 0 and faces +z (towards the
 * viewer). +x is the reading direction, +y is "up". The text is centred on
 * the origin and fits in the box [-0.5, 0.5] x [-0.5, 0.5].
 */
#ifndef __KANELLABEL_H__
#define __KANELLABEL_H__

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

/* Draws the label with the current OpenGL matrix as its frame, in the colour
 * (r, g, b, a). The caller puts the origin on the centre of the face, scales
 * so that the box [-0.5, 0.5] is as wide as the label should be, and turns +z
 * to the outside of the face. A polygon offset pulls the digits towards the
 * viewer so they do not flicker against the face under them. The OpenGL state
 * that is changed is put back. */
void kanelLabelDraw(int number, float r, float g, float b, float a);

#endif
