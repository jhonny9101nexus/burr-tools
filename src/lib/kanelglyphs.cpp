/* BurrTools -- see kanelglyphs.h */
#include "kanelglyphs.h"

#include <algorithm>

namespace {

/* One digit is a box DIGIT_W wide and 1 high, made of up to seven bars. */
const float DIGIT_W = 0.6f;
const float THICK   = 0.14f;
const float GAP     = 0.2f;     /* space between two digits */
const float UNDERLINE_GAP = 0.1f;   /* between a 6 and its bar */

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
  /* the bar under a 6, apart from the digit by UNDERLINE_GAP */
  if (digit == 6) q.push_back({x, -(UNDERLINE_GAP + t), x + w, -UNDERLINE_GAP});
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

  bool underline = false;
  for (int i = 0; i < n; i++)
    if (digits[i] == 6)
      underline = true;

  /* before scaling the digits stand on y = 0 and are 1 high; the bar of a 6
   * goes below that */
  const float bottom = underline ? -(UNDERLINE_GAP + THICK) : 0.0f;
  const float height = 1.0f - bottom;
  for (int i = 0; i < n; i++)
    addDigit(q, digits[n - 1 - i], i * (DIGIT_W + GAP));

  /* centre on the ink, not on the cells: a 1 has its bars at the right of its cell */
  float left = q[0].x0, right = q[0].x1;
  for (const kanelQuad_t & r : q) {
    left = std::min(left, r.x0);
    right = std::max(right, r.x1);
  }
  const float width = right - left;
  const float scale = std::min(1.0f / width, 1.0f / height);

  for (kanelQuad_t & r : q) {
    r.x0 = (r.x0 - (left + right) / 2) * scale;
    r.x1 = (r.x1 - (left + right) / 2) * scale;
    r.y0 = (r.y0 - (bottom + 1.0f) / 2) * scale;
    r.y1 = (r.y1 - (bottom + 1.0f) / 2) * scale;
  }
  return q;
}

double kanelThinnestStroke(int number) {
  double thin = 0;
  for (const kanelQuad_t & r : kanelLabelQuads(number)) {
    const double s = std::min((double)(r.x1 - r.x0), (double)(r.y1 - r.y0));
    if (thin == 0 || s < thin) thin = s;
  }
  return thin;
}

bool kanelLabelIsLight(float pieceR, float pieceG, float pieceB) {
  /* Rec. 709 luminance; a dark piece gets a light label and the other way round. */
  return 0.2126f * pieceR + 0.7152f * pieceG + 0.0722f * pieceB < 0.5f;
}
