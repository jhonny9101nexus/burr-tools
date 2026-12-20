/* BurrTools -- see kanellabel.h */
#include "kanellabel.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/gl.h>
#pragma GCC diagnostic pop

void kanelLabelDraw(int number, float r, float g, float b, float a) {
  const std::vector<kanelQuad_t> q = kanelLabelQuads(number);
  if (q.empty())
    return;

  const GLboolean wasOffset = glIsEnabled(GL_POLYGON_OFFSET_FILL);
  const GLboolean wasLight  = glIsEnabled(GL_LIGHTING);
  const GLboolean wasBlend  = glIsEnabled(GL_BLEND);

  glDisable(GL_LIGHTING);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(-2.0f, -2.0f);
  if (a < 1.0f) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }

  glColor4f(r, g, b, a);
  glNormal3f(0, 0, 1);
  glBegin(GL_QUADS);
  for (const kanelQuad_t & k : q) {
    glVertex3f(k.x0, k.y0, 0);
    glVertex3f(k.x1, k.y0, 0);
    glVertex3f(k.x1, k.y1, 0);
    glVertex3f(k.x0, k.y1, 0);
  }
  glEnd();

  if (!wasBlend)  glDisable(GL_BLEND);
  if (wasLight)   glEnable(GL_LIGHTING);
  if (!wasOffset) glDisable(GL_POLYGON_OFFSET_FILL);
}
