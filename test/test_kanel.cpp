#include <catch2/catch_test_macros.hpp>

#include "test_helpers.h"

#include "lib/gridtype.h"
#include "lib/kanel.h"
#include "lib/voxel.h"

#include <memory>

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
