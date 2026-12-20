/* BurrTools -- see kanel.h */
#include "kanel.h"
#include "voxel.h"
#include "assembly.h"
#include "bt_assert.h"
#include "gridtype.h"
#include "problem.h"

#include <algorithm>
#include <map>
#include <set>
#include <vector>

namespace {

/* bit value for each inner cell, indexed [z][y][u-2].
 * Source: puzzlecad-burr-stick.scad (Aaron Siegel), kaenel_number_to_burr_info:
 *   layer z=0: y=0 -> bits 12,8,9,13   y=1 -> bits 14,10,11,15
 *   layer z=1: y=0 -> bits 0..3        y=1 -> bits 4..7
 * DO NOT CHANGE: it is the contract with the printed pieces. */
const unsigned int bitTable[2][2][4] = {
  /* z=0 */ { /* y=0 */ {4096, 256, 512, 8192},  /* y=1 */ {16384, 1024, 2048, 32768} },
  /* z=1 */ { /* y=0 */ {1, 2, 4, 8},            /* y=1 */ {16, 32, 64, 128} }
};

unsigned int cellBit(int u, int y, int z) { return bitTable[z][y][u-2]; }

int cellIndex(int u, int y, int z) { return (u-2) + 4*y + 8*z; }

/* the 8 proper rotations of the bar as permutations of the 16 inner cells */
const std::vector<std::vector<int>> & rotations() {
  static std::vector<std::vector<int>> rots;
  if (!rots.empty()) return rots;

  auto g1 = [](int c) { int u=c%4+2, y=(c/4)%2, z=c/8; return cellIndex(u, z, 1-y); };
  auto g2 = [](int c) { int u=c%4+2, y=(c/4)%2, z=c/8; return cellIndex(7-u, 1-y, z); };

  std::vector<int> id(16);
  for (int i = 0; i < 16; i++) id[i] = i;

  std::set<std::vector<int>> seen;
  std::vector<std::vector<int>> todo;
  seen.insert(id);
  todo.push_back(id);
  while (!todo.empty()) {
    std::vector<int> p = todo.back();
    todo.pop_back();
    for (int g = 0; g < 2; g++) {
      std::vector<int> n(16);
      for (int i = 0; i < 16; i++) n[i] = g ? g2(p[i]) : g1(p[i]);
      if (seen.insert(n).second) todo.push_back(n);
    }
  }
  rots.assign(seen.begin(), seen.end());
  return rots;
}

unsigned int cellToBit(int c) { return cellBit(c%4+2, (c/4)%2, c/8); }

unsigned int applyPerm(const std::vector<int> & perm, unsigned int mask) {
  unsigned int r = 0;
  for (int c = 0; c < 16; c++)
    if (mask & cellToBit(c))
      r |= cellToBit(perm[c]);
  return r;
}

unsigned int canonicalMask(unsigned int mask) {
  unsigned int best = ~0u;
  for (const auto & r : rotations())
    best = std::min(best, applyPerm(r, mask));
  return best;
}

}

int kanelFromMask(unsigned int removedMask) {
  return 1 + (int)canonicalMask(removedMask);
}

int kanelMirrorFromMask(unsigned int removedMask) {
  std::vector<int> m(16);
  for (int c = 0; c < 16; c++) {
    int u=c%4+2, y=(c/4)%2, z=c/8;
    m[c] = cellIndex(7-u, y, z);
  }
  return kanelFromMask(applyPerm(m, removedMask));
}

namespace {

/* The geometry of a standard burr bar found in a voxel space: where it is, along
 * which world axis it runs, and which of its 16 inner cells are missing. The
 * bar's own frame is (u, y, z): u runs along the long axis a (world axis a, in the
 * direction of growing coordinates), y along ay and z along az, where (a, ay, az)
 * is a cyclic permutation of (0, 1, 2). */
struct bar_t {
  int lo[3];
  int a, ay, az;
  int L;
  unsigned int removed;
};

bool extractBar(const voxel_c * v, bar_t & b) {

  if (!v || v->getGridType()->getType() != gridType_c::GT_BRICKS)
    return false;

  /* only plain filled/empty voxels */
  for (unsigned int i = 0; i < v->getXYZ(); i++)
    if (v->isVariable(i))
      return false;

  int lo[3] = { 1<<30, 1<<30, 1<<30 };
  int hi[3] = { -1, -1, -1 };
  for (unsigned int x = 0; x < v->getX(); x++)
    for (unsigned int y = 0; y < v->getY(); y++)
      for (unsigned int z = 0; z < v->getZ(); z++)
        if (v->isFilled(x, y, z)) {
          int c[3] = { (int)x, (int)y, (int)z };
          for (int i = 0; i < 3; i++) { lo[i] = std::min(lo[i], c[i]); hi[i] = std::max(hi[i], c[i]); }
        }
  if (hi[0] < 0) return false;
  int ext[3] = { hi[0]-lo[0]+1, hi[1]-lo[1]+1, hi[2]-lo[2]+1 };

  /* long axis: the one with length >= 6; the other two must be 2 */
  int a = -1;
  for (int i = 0; i < 3; i++)
    if (ext[i] >= 6) { if (a >= 0) return false; a = i; }
  if (a < 0 || (ext[a] % 2) != 0) return false;
  /* even (cyclic) permutation keeps handedness, so mirror stays a mirror */
  int ay = (a+1)%3, az = (a+2)%3;
  if (ext[ay] != 2 || ext[az] != 2) return false;

  /* padding on each side of the 4 inner columns: pad = (L-4)/2,
   * the inner cell u (2..5) sits at x = pad + (u-2) */
  const int L = ext[a];
  const int pad = (L-4)/2;

  unsigned int removed = 0;
  for (int x = 0; x < L; x++)
    for (int y = 0; y < 2; y++)
      for (int z = 0; z < 2; z++) {
        int p[3];
        p[a] = lo[a]+x; p[ay] = lo[ay]+y; p[az] = lo[az]+z;
        bool filled = v->isFilled(p[0], p[1], p[2]);
        int u = x - pad + 2;
        if (u < 2 || u > 5) {
          if (!filled) return false;      /* padding/end cells must be solid */
        } else if (!filled) {
          removed |= cellBit(u, y, z);
        }
      }

  for (int i = 0; i < 3; i++) b.lo[i] = lo[i];
  b.a = a; b.ay = ay; b.az = az;
  b.L = L;
  b.removed = removed;
  return true;
}

/* (u, y, z) of an inner cell index, see cellIndex() */
void cellCoords(int c, int * co) { co[0] = c%4+2; co[1] = (c/4)%2; co[2] = c/8; }

}

kanelInfo_t kanelClassify(const voxel_c * v) {
  kanelInfo_t r = { false, 0, 0, 0, false };

  bar_t b;
  if (!extractBar(v, b))
    return r;

  r.applicable = true;
  r.length = b.L;
  r.kanel = kanelFromMask(b.removed);
  r.mirror = kanelMirrorFromMask(b.removed);
  r.selfMirror = (r.kanel == r.mirror);
  return r;
}

kanelLabel_t kanelLabelPlacement(const voxel_c * v) {
  kanelLabel_t r = { false, 0, 0, false, 0, 0, 0, 0, { 0, 0, 0 } };

  bar_t b;
  if (!extractBar(v, b))
    return r;

  /* The rotation that brings the bar to its canonical form (the one that gives
   * the smallest mask, see canonicalMask()). In that form the label sits on the
   * end of u = 2, looking out along -u, with "up" = +z and the text read along
   * -y. Several rotations can give the smallest mask when the bar has a
   * symmetry; then take the one that puts the label on the low end of the axis
   * and, after that, the first one, so the answer never changes. */
  unsigned int bestMask = ~0u;
  int best[3][3] = {};          /* columns: where e_u, e_y, e_z of the bar go */
  bool bestHigh = true;

  for (const auto & rot : rotations()) {
    const unsigned int m = applyPerm(rot, b.removed);

    int o[3], cu[3], cy[3], cz[3];
    cellCoords(rot[cellIndex(2, 0, 0)], o);
    cellCoords(rot[cellIndex(3, 0, 0)], cu);
    cellCoords(rot[cellIndex(2, 1, 0)], cy);
    cellCoords(rot[cellIndex(2, 0, 1)], cz);

    int col[3][3];
    for (int i = 0; i < 3; i++) {
      col[0][i] = cu[i] - o[i];
      col[1][i] = cy[i] - o[i];
      col[2][i] = cz[i] - o[i];
    }

    /* the label looks out along -u of the canonical form, so it is on the high
     * end when the bar's own +u maps onto canonical -u */
    const bool high = (col[0][0] < 0);

    if (m < bestMask || (m == bestMask && bestHigh && !high)) {
      bestMask = m;
      bestHigh = high;
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
          best[i][j] = col[i][j];
    }
  }

  /* the bar's own direction i (0 = u, 1 = y, 2 = z) is world axis w[i] */
  const int w[3] = { b.a, b.ay, b.az };

  /* canonical direction d' -> the bar's own direction M^T d', whose component i
   * is the dot product of column i with d' */
  auto pull = [&](int c0, int c1, int c2, int * axis, int * sign) {
    for (int i = 0; i < 3; i++) {
      int d = best[i][0]*c0 + best[i][1]*c1 + best[i][2]*c2;
      if (d != 0) { *axis = w[i]; *sign = d; }
    }
  };

  int nAxis = 0, nSign = 0;
  pull(-1, 0, 0, &nAxis, &nSign);       /* out of the end face */
  pull(0, 0, 1, &r.upAxis, &r.upSign);  /* up of the text */
  pull(0, -1, 0, &r.readAxis, &r.readSign);

  r.applicable = true;
  r.kanel = 1 + (int)bestMask;
  r.axis = nAxis;
  r.endHigh = (nSign > 0);
  /* the middle of the 2 x 2 end face: one cell in from the bar's edge on the two
   * short sides, and on the long side the end of the bar */
  r.centre[b.a]  = (float)(b.lo[b.a] + (r.endHigh ? b.L : 0));
  r.centre[b.ay] = (float)(b.lo[b.ay] + 1);
  r.centre[b.az] = (float)(b.lo[b.az] + 1);
  return r;
}

std::vector<kanelRow_t> kanelRowsOfAssembly(const problem_c & pr, const assembly_c & assm) {
  /* the piece numbers of the problem and of the assembly must agree; in a
   * release build we still never read past the shorter of the two */
  bt_assert(pr.getNumberOfPieces() == assm.placementCount());
  const unsigned int pieces = std::min(pr.getNumberOfPieces(), assm.placementCount());

  /* shape id -> placed pieces */
  std::map<unsigned int, unsigned int> placed;
  for (unsigned int p = 0; p < pieces; p++)
    if (assm.isPlaced(p))
      placed[pr.getShapeIdOfPart(pr.getPartIdToPieceId(p))]++;

  std::vector<kanelRow_t> rows;
  for (const auto & s : placed) {
    /* any piece of the shape will do, they all share one voxel space */
    unsigned int part = pr.getPartIdForShape(s.first);
    kanelInfo_t k = kanelClassify(pr.getPartShape(part));
    if (k.applicable)
      rows.push_back({ s.first, k.kanel, s.second });
  }

  std::sort(rows.begin(), rows.end(), [](const kanelRow_t & a, const kanelRow_t & b) {
    return a.kanel != b.kanel ? a.kanel < b.kanel : a.shape < b.shape;
  });
  return rows;
}
