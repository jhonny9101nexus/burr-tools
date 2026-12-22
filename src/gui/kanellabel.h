/* BurrTools -- the Kanel number drawn as digits on the end face of a bar.
 *
 * The geometry of the digits, and its local frame, are in kanelglyphs.h; this
 * file only holds the OpenGL calls.
 */
#ifndef __KANELLABEL_H__
#define __KANELLABEL_H__

#include "../lib/kanelglyphs.h"

/* Draws the label with the current OpenGL matrix as its frame, in the colour
 * (r, g, b, a). The caller puts the origin on the centre of the face, scales
 * so that the box [-0.5, 0.5] is as wide as the label should be, and turns +z
 * to the outside of the face. A polygon offset pulls the digits towards the
 * viewer so they do not flicker against the face under them. The OpenGL state
 * that is changed is put back. */
void kanelLabelDraw(int number, float r, float g, float b, float a);

#endif
