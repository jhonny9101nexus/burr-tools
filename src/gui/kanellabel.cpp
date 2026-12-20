/* BurrTools -- see kanellabel.h */
#include "kanellabel.h"

#include <algorithm>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/gl.h>
#pragma GCC diagnostic pop

namespace {

/* One digit is a box DIGIT_W wide and 1 high, made of up to seven bars. */
const float DIGIT_W = 0.6f;
const float THICK   = 0.14f;
const float GAP     = 0.2f;     /* space between two digits */

enum { SEG_A = 1, SEG_B = 2, SEG_C = 4, SEG_D = 8, SEG_E = 16, SEG_F = 32, SEG_G = 64 };

/*   aaa
 *  f   b
 *   ggg
 *  e   c
 *   ddd   */
const unsigned char SEGMENTS[10] = {
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,
  SEG_B | SEG_C,
  SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,
  SEG_B | SEG_C | SEG_F | SEG_G,
  SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,
  SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,
  SEG_A | SEG_B | SEG_C,
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G,
};

void addDigit(std::vector<kanelQuad_t> & q, int digit, float x) {
  const unsigned char s = SEGMENTS[digit];
  const float w = DIGIT_W, t = THICK, h = 1.0f;
  if (s & SEG_A) q.push_back({x,       h - t,           x + w,     h});
  if (s & SEG_D) q.push_back({x,       0,               x + w,     t});
  if (s & SEG_G) q.push_back({x,       (h - t) / 2,     x + w,     (h + t) / 2});
  if (s & SEG_F) q.push_back({x,       h / 2,           x + t,     h});
  if (s & SEG_B) q.push_back({x + w - t, h / 2,         x + w,     h});
  if (s & SEG_E) q.push_back({x,       0,               x + t,     h / 2});
  if (s & SEG_C) q.push_back({x + w - t, 0,             x + w,     h / 2});
}

}

std::vector<kanelQuad_t> kanelLabelQuads(int number) {
  std::vector<kanelQuad_t> q;
  if (number < 0)
    return q;

  int digits[8];
  int n = 0;
  do {
    digits[n++] = number % 10;
    number /= 10;
  } while (number > 0 && n < 8);
  if (number > 0 || n > 5)
    return q;

  const float width = n * DIGIT_W + (n - 1) * GAP;
  const float scale = std::min(1.0f / width, 1.0f);   /* height is 1 before scaling */
  for (int i = 0; i < n; i++)
    addDigit(q, digits[n - 1 - i], i * (DIGIT_W + GAP));

  for (kanelQuad_t & r : q) {
    r.x0 = (r.x0 - width / 2) * scale;
    r.x1 = (r.x1 - width / 2) * scale;
    r.y0 = (r.y0 - 0.5f) * scale;
    r.y1 = (r.y1 - 0.5f) * scale;
  }
  return q;
}

bool kanelLabelIsLight(float pieceR, float pieceG, float pieceB) {
  /* Rec. 709 luminance; a dark piece gets a light label and the other way round. */
  return 0.2126f * pieceR + 0.7152f * pieceG + 0.0722f * pieceB < 0.5f;
}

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
