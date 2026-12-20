#include <catch2/catch_test_macros.hpp>

#include "test_helpers.h"

#include "lib/assembly.h"
#include "lib/bt_assert.h"
#include "lib/gridtype.h"
#include "lib/kanel.h"
#include "lib/problem.h"
#include "lib/puzzle.h"
#include "lib/voxel.h"
#include "../src/gui/kanelglyphs.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

using namespace bttest;

/* Independent re-implementation of puzzlecad-burr-stick.scad
 * (kaenel_number_to_burr_info), written as bit INDEXES exactly as in that
 * file, so that it does not share the table with src/lib/kanel.cpp.
 * layer = z, row = y, column = u-2. */
static const int SCAD_BIT[2][2][4] = {
  { {12, 8, 9, 13}, {14, 10, 11, 15} },
  { {0, 1, 2, 3},   {4, 5, 6, 7} }
};

/* Build a bar of length L along `axis` from a Kaenel number, the way
 * burr_stick() does (padding of solid cubes at both sides). Index in
 * BurrTools is x + sx*(y + sy*z) when axis == 0. */
static std::unique_ptr<voxel_c> stick(gridType_c & gt, int kaenel, int L = 6, int axis = 0) {
  unsigned int dim[3] = { 2, 2, 2 };
  dim[axis] = L;
  auto v = makeVoxel(gt, dim[0], dim[1], dim[2]);
  v->setAll(voxel_c::VX_FILLED);
  int pad = (L-4)/2, mask = kaenel-1;
  for (int z = 0; z < 2; z++)
    for (int y = 0; y < 2; y++)
      for (int c = 0; c < 4; c++)
        if ((mask >> SCAD_BIT[z][y][c]) & 1) {
          unsigned int p[3];
          p[axis] = pad+c; p[(axis+1)%3] = y; p[(axis+2)%3] = z;
          v->setState(p[0], p[1], p[2], voxel_c::VX_EMPTY);
        }
  return v;
}

TEST_CASE("kanel: a solid bar is number 1", "[kanel]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  kanelInfo_t k = kanelClassify(stick(gt, 1).get());
  REQUIRE(k.applicable);
  REQUIRE(k.kanel == 1);
  REQUIRE(k.length == 6);
  REQUIRE(k.selfMirror);
}

TEST_CASE("kanel: verified mirror pairs", "[kanel]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const int pairs[][2] = { {990,956}, {960,992}, {359,615}, {476,702}, {512,768}, {911,792}, {999,887} };
  for (auto & p : pairs) {
    kanelInfo_t a = kanelClassify(stick(gt, p[0]).get());
    kanelInfo_t b = kanelClassify(stick(gt, p[1]).get());
    REQUIRE(a.applicable); REQUIRE(b.applicable);
    REQUIRE(a.kanel == p[0]); REQUIRE(a.mirror == p[1]);
    REQUIRE(b.kanel == p[1]); REQUIRE(b.mirror == p[0]);
    REQUIRE_FALSE(a.selfMirror);
  }
}

TEST_CASE("kanel: achiral pieces are their own mirror", "[kanel]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int n : { 928, 1024 }) {
    kanelInfo_t k = kanelClassify(stick(gt, n).get());
    REQUIRE(k.kanel == n);
    REQUIRE(k.selfMirror);
  }
}

TEST_CASE("kanel: every classic number decodes back to itself or a rotation of it", "[kanel]") {
  /* mandatory check of the notes: generate, decode, compare. Compare
   * canonical numbers so that rotations of the same physical piece match. */
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int n = 1; n <= 4096; n += 13) {
    int c = kanelClassify(stick(gt, n).get()).kanel;
    REQUIRE(kanelClassify(stick(gt, c).get()).kanel == c);   /* canonical is stable */
    REQUIRE(kanelFromMask(n-1) == c);
  }
}

TEST_CASE("kanel: result does not depend on axis, and length is reported", "[kanel]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int n : { 990, 512, 359, 1000 })
    for (int L : { 6, 8 })
      for (int axis = 0; axis < 3; axis++) {
        kanelInfo_t k = kanelClassify(stick(gt, n, L, axis).get());
        REQUIRE(k.applicable);
        REQUIRE(k.length == L);
        REQUIRE(k.kanel == kanelFromMask(n-1));
        REQUIRE(k.mirror == kanelMirrorFromMask(n-1));
      }
}

TEST_CASE("kanel: non standard shapes are not applicable", "[kanel]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = makeVoxel(gt, 3, 3, 3);
  v->setAll(voxel_c::VX_FILLED);
  REQUIRE_FALSE(kanelClassify(v.get()).applicable);

  auto w = stick(gt, 1);               /* an end cell missing */
  w->setState(0, 0, 0, voxel_c::VX_EMPTY);
  REQUIRE_FALSE(kanelClassify(w.get()).applicable);

  auto z = stick(gt, 1, 8);            /* padding cell missing in L=8 */
  z->setState(1, 0, 0, voxel_c::VX_EMPTY);
  REQUIRE_FALSE(kanelClassify(z.get()).applicable);
}

/* ---- kanelRowsOfAssembly: the table of the Resolution tab ---- */

namespace {

/* A puzzle with the given shapes and one problem that uses each shape at most
 * maxes[i] times. The result is a solid cube, nothing here solves anything. */
struct RowsFixture {
  std::unique_ptr<puzzle_c> puzzle;
  problem_c * problem = nullptr;
  std::vector<unsigned int> shape;
};

RowsFixture makeRowsFixture(std::vector<std::unique_ptr<voxel_c>> shapes,
                            const std::vector<unsigned int> & maxes) {
  RowsFixture f;
  f.puzzle = std::make_unique<puzzle_c>(std::make_unique<gridType_c>(gridType_c::GT_BRICKS));
  const gridType_c & gt = *f.puzzle->getGridType();

  for (auto & s : shapes) f.shape.push_back(f.puzzle->addShape(std::move(s)));
  unsigned int result = f.puzzle->addShape(makeVoxel(gt, 6, 6, 6));

  f.problem = f.puzzle->getProblem(f.puzzle->addProblem());
  f.problem->setResultId(result);
  for (size_t i = 0; i < maxes.size(); i++)
    f.problem->setShapeMaximum(f.shape[i], maxes[i]);
  return f;
}

/* an assembly in which piece p is placed when placed(p) is true */
template <class F>
std::unique_ptr<assembly_c> makeAssembly(const RowsFixture & f, F placed) {
  auto a = std::make_unique<assembly_c>(f.puzzle->getGridType());
  for (unsigned int p = 0; p < f.problem->getNumberOfPieces(); p++) {
    if (placed(p)) a->addPlacement(0, 0, 0, 0);
    else           a->addNonPlacement();
  }
  return a;
}

}

TEST_CASE("kanel rows: one row per shape, with the number of placed pieces", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(stick(gt, 990));
  shapes.push_back(stick(gt, 512));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 3, 1 });
  REQUIRE(f.problem->getNumberOfPieces() == 4);

  auto a = makeAssembly(f, [](unsigned int) { return true; });
  std::vector<kanelRow_t> rows = kanelRowsOfAssembly(*f.problem, *a);

  REQUIRE(rows.size() == 2);
  /* sorted by Kanel number, not by shape id: 512 comes before 990 */
  REQUIRE(rows[0].kanel == kanelFromMask(512-1));
  REQUIRE(rows[0].shape == f.shape[1]);
  REQUIRE(rows[0].count == 1);
  REQUIRE(rows[1].kanel == kanelFromMask(990-1));
  REQUIRE(rows[1].shape == f.shape[0]);
  REQUIRE(rows[1].count == 3);
}

TEST_CASE("kanel rows: pieces that are not placed are not counted", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(stick(gt, 990));
  shapes.push_back(stick(gt, 512));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 3, 1 });

  /* only the first piece of the problem is placed */
  auto a = makeAssembly(f, [](unsigned int p) { return p == 0; });
  std::vector<kanelRow_t> rows = kanelRowsOfAssembly(*f.problem, *a);
  REQUIRE(rows.size() == 1);
  REQUIRE(rows[0].count == 1);

  auto none = makeAssembly(f, [](unsigned int) { return false; });
  REQUIRE(kanelRowsOfAssembly(*f.problem, *none).empty());
}

TEST_CASE("kanel rows: shapes that are no burr bar get no row", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto cube = makeVoxel(gt, 3, 3, 3);
  cube->setAll(voxel_c::VX_FILLED);

  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(std::move(cube));
  shapes.push_back(stick(gt, 990));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 2, 1 });

  auto a = makeAssembly(f, [](unsigned int) { return true; });
  std::vector<kanelRow_t> rows = kanelRowsOfAssembly(*f.problem, *a);
  REQUIRE(rows.size() == 1);
  REQUIRE(rows[0].shape == f.shape[1]);

  /* a problem of no bars at all gives no table */
  std::vector<std::unique_ptr<voxel_c>> only;
  only.push_back(makeVoxel(gt, 2, 2, 2));
  only[0]->setAll(voxel_c::VX_FILLED);
  RowsFixture g = makeRowsFixture(std::move(only), { 2 });
  auto b = makeAssembly(g, [](unsigned int) { return true; });
  REQUIRE(kanelRowsOfAssembly(*g.problem, *b).empty());
}

TEST_CASE("kanel rows: equal numbers of different lengths stay separate rows, ordered by shape", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(stick(gt, 990, 8));
  shapes.push_back(stick(gt, 990, 6));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 1, 2 });

  auto a = makeAssembly(f, [](unsigned int) { return true; });
  std::vector<kanelRow_t> rows = kanelRowsOfAssembly(*f.problem, *a);

  REQUIRE(rows.size() == 2);
  REQUIRE(rows[0].kanel == rows[1].kanel);
  REQUIRE(rows[0].shape < rows[1].shape);
  REQUIRE(rows[0].shape == f.shape[0]);
  REQUIRE(rows[0].count == 1);
  REQUIRE(rows[1].count == 2);
}

TEST_CASE("kanel rows: a mirror pair gives two rows", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(stick(gt, 990));
  shapes.push_back(stick(gt, 956));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 1, 1 });

  auto a = makeAssembly(f, [](unsigned int) { return true; });
  std::vector<kanelRow_t> rows = kanelRowsOfAssembly(*f.problem, *a);
  REQUIRE(rows.size() == 2);
  REQUIRE(rows[0].kanel == 956);
  REQUIRE(rows[1].kanel == 990);
}

#ifndef NDEBUG
TEST_CASE("kanel rows: an assembly with a different piece count is rejected in debug builds", "[kanel][rows]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  std::vector<std::unique_ptr<voxel_c>> shapes;
  shapes.push_back(stick(gt, 990));
  RowsFixture f = makeRowsFixture(std::move(shapes), { 2 });

  assembly_c a(f.puzzle->getGridType());
  a.addPlacement(0, 0, 0, 0);   /* the problem has 2 pieces, the assembly 1 */
  REQUIRE_THROWS_AS(kanelRowsOfAssembly(*f.problem, a), assert_exception);
}
#endif

/* ---- kanelLabelPlacement: where the number goes and how it reads ---- */

namespace {

/* Read a bar back in the frame that a label placement describes: x' goes into the
 * bar from the label end, y' against the reading direction, z' is "up". If the
 * placement is right the cells read in that frame are the canonical bar, whose
 * missing-cell mask is kanel-1 in the bit layout of puzzlecad (SCAD_BIT). */
unsigned int maskInLabelFrame(const voxel_c & v, const kanelLabel_t & p, int L) {
  int lo[3] = { 1<<30, 1<<30, 1<<30 }, hi[3] = { -1, -1, -1 };
  for (unsigned int x = 0; x < v.getX(); x++)
    for (unsigned int y = 0; y < v.getY(); y++)
      for (unsigned int z = 0; z < v.getZ(); z++)
        if (v.isFilled(x, y, z)) {
          int c[3] = { (int)x, (int)y, (int)z };
          for (int i = 0; i < 3; i++) { lo[i] = std::min(lo[i], c[i]); hi[i] = std::max(hi[i], c[i]); }
        }

  /* the three directions of the canonical frame, as (world axis, sign) */
  const int ax[3] = { p.axis, p.readAxis, p.upAxis };
  const int sg[3] = { p.endHigh ? -1 : 1, -p.readSign, p.upSign };

  unsigned int mask = 0;
  const int pad = (L-4)/2;
  for (int x = 0; x < L; x++)
    for (int y = 0; y < 2; y++)
      for (int z = 0; z < 2; z++) {
        const int step[3] = { x, y, z };
        int cell[3] = { 0, 0, 0 };
        for (int i = 0; i < 3; i++)
          cell[ax[i]] = (sg[i] > 0 ? lo[ax[i]] + step[i] : hi[ax[i]] - step[i]);
        const int u = x - pad;
        if (u < 0 || u > 3) continue;
        if (!v.isFilled(cell[0], cell[1], cell[2]))
          mask |= 1u << SCAD_BIT[z][y][u];
      }
  return mask;
}

}

TEST_CASE("kanel label: an unrotated bar matches puzzlecad", "[kanel][label]") {
  gridType_c gt(gridType_c::GT_BRICKS);

  /* chiral, no symmetry: the answer is unique. Kanel 2 has its only notch at the
   * u = 2 end, and puzzlecad stamps that end: x-, up +z, read towards -y. */
  for (int n : { 2, 24 })
    for (int L : { 6, 8 })
      for (int axis = 0; axis < 3; axis++) {
        kanelLabel_t p = kanelLabelPlacement(stick(gt, n, L, axis).get());
        REQUIRE(p.applicable);
        REQUIRE(p.kanel == n);
        REQUIRE(p.axis == axis);
        REQUIRE_FALSE(p.endHigh);
        REQUIRE(p.upAxis == (axis+2)%3);   REQUIRE(p.upSign == 1);
        REQUIRE(p.readAxis == (axis+1)%3); REQUIRE(p.readSign == -1);
        /* the face in the middle of the low end of a bar that starts at the origin */
        float c[3] = { 1, 1, 1 };
        c[axis] = 0;
        for (int i = 0; i < 3; i++) REQUIRE(p.centre[i] == c[i]);
      }
}

TEST_CASE("kanel label: it follows the bar through every orientation", "[kanel][label]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const unsigned int trans = gt.getSymmetries()->getNumTransformationsMirror();

  /* symmetric bars (103, 1024, 928, 1), chiral ones, and both lengths. Mirror
   * transformations are included: the placed bar is then the mirror piece and the
   * placement must describe that voxel as it lies. */
  for (int n : { 1, 2, 24, 103, 200, 760, 960, 992, 1024, 928, 990 })
    for (int L : { 6, 8 })
      for (unsigned int t = 0; t < trans; t++) {
        auto v = stick(gt, n, L);
        REQUIRE(v->transform(t));

        kanelInfo_t k = kanelClassify(v.get());
        kanelLabel_t p = kanelLabelPlacement(v.get());
        REQUIRE(k.applicable);
        REQUIRE(p.applicable);
        REQUIRE(p.kanel == k.kanel);

        /* the three directions are three different axes */
        REQUIRE(p.axis != p.upAxis);
        REQUIRE(p.axis != p.readAxis);
        REQUIRE(p.upAxis != p.readAxis);

        /* the long axis really is the one of the bar */
        const int ext[3] = { (int)v->getX(), (int)v->getY(), (int)v->getZ() };
        REQUIRE(ext[p.axis] == L);

        REQUIRE(maskInLabelFrame(*v, p, L) == (unsigned int)(p.kanel - 1));

        /* the centre is the middle of the end face: on the end of the bar along the
         * long axis and in the middle of the 2 x 2 across it */
        float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1, -1, -1 };
        for (unsigned int x = 0; x < v->getX(); x++)
          for (unsigned int y = 0; y < v->getY(); y++)
            for (unsigned int z = 0; z < v->getZ(); z++)
              if (v->isFilled(x, y, z)) {
                const float c[3] = { (float)x, (float)y, (float)z };
                for (int i = 0; i < 3; i++) { lo[i] = std::min(lo[i], c[i]); hi[i] = std::max(hi[i], c[i]); }
              }
        for (int i = 0; i < 3; i++) {
          const float want = (i != p.axis) ? lo[i] + 1 : (p.endHigh ? hi[i] + 1 : lo[i]);
          REQUIRE(p.centre[i] == want);
        }

        /* read x up points out of the end face, so the text is not mirrored
         * when seen from outside */
        int read[3] = { 0, 0, 0 }, up[3] = { 0, 0, 0 }, out[3] = { 0, 0, 0 };
        read[p.readAxis] = p.readSign;
        up[p.upAxis] = p.upSign;
        out[p.axis] = p.endHigh ? 1 : -1;
        REQUIRE(read[1]*up[2] - read[2]*up[1] == out[0]);
        REQUIRE(read[2]*up[0] - read[0]*up[2] == out[1]);
        REQUIRE(read[0]*up[1] - read[1]*up[0] == out[2]);
      }
}

TEST_CASE("kanel label: a symmetric bar always gives the same low end", "[kanel][label]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  /* 103 reads the same from both ends: the label goes on the low coordinate */
  for (unsigned int t = 0; t < 24; t++) {
    auto v = stick(gt, 103);
    REQUIRE(v->transform(t));
    kanelLabel_t p = kanelLabelPlacement(v.get());
    REQUIRE(p.applicable);
    REQUIRE_FALSE(p.endHigh);
  }
}

TEST_CASE("kanel label: shapes that are no burr bar have no placement", "[kanel][label]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = makeVoxel(gt, 3, 3, 3);
  v->setAll(voxel_c::VX_FILLED);
  REQUIRE_FALSE(kanelLabelPlacement(v.get()).applicable);
  REQUIRE_FALSE(kanelLabelPlacement(nullptr).applicable);
}

/* ---- the digits of the label (geometry only, no OpenGL) ---- */

namespace {

/* the rectangles of a glyph as a sorted list of rounded integers, so that two
 * glyphs can be compared whatever order they were built in */
std::vector<std::array<int, 4>> glyphKey(const std::vector<kanelQuad_t> & q, bool turned) {
  std::vector<std::array<int, 4>> k;
  for (const kanelQuad_t & r : q) {
    const float x0 = turned ? -r.x1 : r.x0, x1 = turned ? -r.x0 : r.x1;
    const float y0 = turned ? -r.y1 : r.y0, y1 = turned ? -r.y0 : r.y1;
    k.push_back({ (int)std::lround(x0 * 1000), (int)std::lround(y0 * 1000),
                  (int)std::lround(x1 * 1000), (int)std::lround(y1 * 1000) });
  }
  std::sort(k.begin(), k.end());
  return k;
}

/* a rectangle that has clear space between it and all the others, below them */
bool hasBarBelow(const std::vector<kanelQuad_t> & q) {
  for (const kanelQuad_t & b : q) {
    bool below = true;
    for (const kanelQuad_t & o : q)
      if (&o != &b && !(b.y1 < o.y0))
        below = false;
    if (below)
      return true;
  }
  return false;
}

}

TEST_CASE("kanel glyphs: only a 6 has a bar under it", "[kanel][glyphs]") {
  for (int d = 0; d <= 9; d++) {
    const std::vector<kanelQuad_t> q = kanelLabelQuads(d);
    REQUIRE_FALSE(q.empty());
    REQUIRE(hasBarBelow(q) == (d == 6));
  }
}

TEST_CASE("kanel glyphs: no digit turns into another when seen upside down", "[kanel][glyphs]") {
  /* a 6 turned half a turn is a 9 without its bar; with it, no digit seen from
   * the other side looks like a different digit */
  for (int a = 0; a <= 9; a++)
    for (int b = 0; b <= 9; b++)
      if (a != b)
        REQUIRE(glyphKey(kanelLabelQuads(a), true) != glyphKey(kanelLabelQuads(b), false));
}

TEST_CASE("kanel glyphs: 911 does not read as 116 upside down", "[kanel][glyphs]") {
  REQUIRE(glyphKey(kanelLabelQuads(911), true) != glyphKey(kanelLabelQuads(116), false));
}

TEST_CASE("kanel glyphs: a 9 turned half a turn is not a 6 with its bar", "[kanel][glyphs]") {
  REQUIRE(glyphKey(kanelLabelQuads(9), true) != glyphKey(kanelLabelQuads(6), false));
}

TEST_CASE("kanel glyphs: a 9 takes no extra height, only a 6 does", "[kanel][glyphs]") {
  auto height = [](int n) {
    float lo = 1e9f, hi = -1e9f;
    for (const kanelQuad_t & r : kanelLabelQuads(n)) { lo = std::min(lo, r.y0); hi = std::max(hi, r.y1); }
    return hi - lo;
  };
  /* numbers without a 6 are drawn at the full size their width allows */
  REQUIRE(std::fabs(height(9)   - height(8))   < 1e-4f);
  REQUIRE(std::fabs(height(99)  - height(88))  < 1e-4f);
  /* 911 and 811 differ only in the first digit and have the same ink width */
  REQUIRE(std::fabs(height(911) - height(811)) < 1e-4f);
  /* the bar of a 6 needs room below it, so the digit itself is drawn smaller */
  REQUIRE(height(6) <= 1.0f + 1e-4f);
}

TEST_CASE("kanel glyphs: the label fits its box and is centred", "[kanel][glyphs]") {
  for (int n : { 0, 6, 9, 24, 103, 911, 1024, 66, 99999 }) {
    const std::vector<kanelQuad_t> q = kanelLabelQuads(n);
    REQUIRE_FALSE(q.empty());
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (const kanelQuad_t & r : q) {
      REQUIRE(r.x0 < r.x1);
      REQUIRE(r.y0 < r.y1);
      x0 = std::min(x0, r.x0); x1 = std::max(x1, r.x1);
      y0 = std::min(y0, r.y0); y1 = std::max(y1, r.y1);
    }
    REQUIRE(x0 >= -0.5f - 1e-4f); REQUIRE(x1 <= 0.5f + 1e-4f);
    REQUIRE(y0 >= -0.5f - 1e-4f); REQUIRE(y1 <= 0.5f + 1e-4f);
    REQUIRE(std::fabs(x0 + x1) < 1e-4f);
    REQUIRE(std::fabs(y0 + y1) < 1e-4f);
  }
}

TEST_CASE("kanel glyphs: numbers out of range give nothing", "[kanel][glyphs]") {
  REQUIRE(kanelLabelQuads(-1).empty());
  REQUIRE(kanelLabelQuads(100000).empty());
  REQUIRE_FALSE(kanelLabelQuads(99999).empty());
}
