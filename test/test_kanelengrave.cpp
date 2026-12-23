#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "test_helpers.h"

#include "lib/cubemesh.h"
#include "lib/gridtype.h"
#include "lib/kanel.h"
#include "lib/kanelengrave.h"
#include "lib/kanelglyphs.h"
#include "lib/voxel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

using namespace bttest;

namespace {

const double GAP = 0.02, BEVEL = 0.05;   // the view's defaults, as in cubePolyhedron callers

/* A bar of length L along `axis`, solid except for one inner cell, which makes it
 * Kanel number 2: a bar that kanelLabelPlacement() accepts and that is not symmetric. */
std::unique_ptr<voxel_c> bar(gridType_c & gt, int L, int axis) {
  unsigned int dim[3] = { 2, 2, 2 };
  dim[axis] = L;
  auto v = makeVoxel(gt, dim[0], dim[1], dim[2]);
  v->setAll(voxel_c::VX_FILLED);
  unsigned int p[3];
  p[axis] = (L - 4) / 2; p[(axis + 1) % 3] = 0; p[(axis + 2) % 3] = 1;
  v->setState(p[0], p[1], p[2], voxel_c::VX_EMPTY);
  return v;
}

cubeMesh::mesh_s meshOf(const voxel_c & v) {
  const int nx = v.getX(), ny = v.getY(), nz = v.getZ();
  std::vector<char> filled(nx * ny * nz, 0);
  for (int z = 0; z < nz; z++)
    for (int y = 0; y < ny; y++)
      for (int x = 0; x < nx; x++)
        filled[x + nx * (y + ny * z)] = v.getState(x, y, z) == voxel_c::VX_FILLED ? 1 : 0;
  cubeMesh::mesh_s m;
  std::string err;
  REQUIRE(cubeMesh::generate(nx, ny, nz, filled, GAP, BEVEL, true, m, err));
  return m;
}

/* every directed edge exactly once, and its reverse once */
bool watertight(const cubeMesh::mesh_s & m) {
  std::map<std::pair<int,int>, int> cnt;
  for (unsigned t = 0; t + 2 < m.tris.size(); t += 3)
    for (int c = 0; c < 3; c++)
      cnt[std::make_pair(m.tris[t + c], m.tris[t + (c + 1) % 3])]++;
  for (const auto & e : cnt) {
    if (e.second != 1) return false;
    if (!cnt.count(std::make_pair(e.first.second, e.first.first))) return false;
  }
  return true;
}

double volume(const cubeMesh::mesh_s & m) {
  double vol = 0;
  for (unsigned t = 0; t + 2 < m.tris.size(); t += 3) {
    const cubeMesh::vec3 & a = m.verts[m.tris[t]], & b = m.verts[m.tris[t + 1]], & c = m.verts[m.tris[t + 2]];
    vol += a.x * (b.y * c.z - b.z * c.y) - a.y * (b.x * c.z - b.z * c.x) + a.z * (b.x * c.y - b.y * c.x);
  }
  return vol / 6;
}

double coord(const cubeMesh::vec3 & v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

/* The label frame written out again here, not shared with the code under test: the
 * point of the label at local (lx, ly), in the voxel space. */
std::array<double, 3> labelPoint(const kanelLabel_t & l, double size, double lx, double ly) {
  std::array<double, 3> p = { l.centre[0], l.centre[1], l.centre[2] };
  p[l.readAxis] += l.readSign * lx * size;
  p[l.upAxis]   += l.upSign   * ly * size;
  return p;
}

/* coordinates, along the long axis, of the flat triangles that cover the point
 * (a, b) of the other two axes (taken in the order axis+1, axis+2), within half a
 * cell of `near`: the end of the bar that is looked at, not the one on the far side */
std::vector<double> levelsAt(const cubeMesh::mesh_s & m, int axis, double a, double b, double near) {
  const int pa = (axis + 1) % 3, pb = (axis + 2) % 3;
  std::vector<double> out;
  for (unsigned t = 0; t + 2 < m.tris.size(); t += 3) {
    const cubeMesh::vec3 * v[3] = { &m.verts[m.tris[t]], &m.verts[m.tris[t + 1]], &m.verts[m.tris[t + 2]] };
    const double h = coord(*v[0], axis);
    if (std::fabs(h - near) > 0.5) continue;
    if (std::fabs(coord(*v[1], axis) - h) > 1e-9 || std::fabs(coord(*v[2], axis) - h) > 1e-9) continue;
    auto cross = [&](int i, int j) {
      return (coord(*v[j], pa) - coord(*v[i], pa)) * (b - coord(*v[i], pb))
           - (coord(*v[j], pb) - coord(*v[i], pb)) * (a - coord(*v[i], pa));
    };
    const double c0 = cross(0, 1), c1 = cross(1, 2), c2 = cross(2, 0);
    if ((c0 > 0 && c1 > 0 && c2 > 0) || (c0 < 0 && c1 < 0 && c2 < 0)) out.push_back(h);
  }
  return out;
}

/* area of the union of the digit rectangles, in label units (overlaps counted once) */
double inkArea(int number) {
  const std::vector<kanelQuad_t> q = kanelLabelQuads(number);
  std::vector<double> xs, ys;
  for (const kanelQuad_t & k : q) { xs.push_back(k.x0); xs.push_back(k.x1); ys.push_back(k.y0); ys.push_back(k.y1); }
  std::sort(xs.begin(), xs.end()); std::sort(ys.begin(), ys.end());
  double area = 0;
  for (size_t i = 0; i + 1 < xs.size(); i++)
    for (size_t j = 0; j + 1 < ys.size(); j++) {
      const double cx = (xs[i] + xs[i + 1]) / 2, cy = (ys[j] + ys[j + 1]) / 2;
      for (const kanelQuad_t & k : q)
        if (cx > k.x0 && cx < k.x1 && cy > k.y0 && cy < k.y1) { area += (xs[i + 1] - xs[i]) * (ys[j + 1] - ys[j]); break; }
    }
  return area;
}

/* a triangle as nine numbers, rotated so that the smallest corner comes first */
typedef std::array<long long, 9> triKey;
std::set<triKey> triangleSet(const cubeMesh::mesh_s & m, bool onlyOffPlane, int axis, double plane) {
  std::set<triKey> s;
  for (unsigned t = 0; t + 2 < m.tris.size(); t += 3) {
    std::array<std::array<long long, 3>, 3> c;
    bool flat = true;
    for (int k = 0; k < 3; k++) {
      const cubeMesh::vec3 & v = m.verts[m.tris[t + k]];
      c[k] = { llround(v.x * 1e9), llround(v.y * 1e9), llround(v.z * 1e9) };
      if (std::fabs(coord(v, axis) - plane) > 1e-9) flat = false;
    }
    if (onlyOffPlane && flat) continue;
    int first = 0;
    for (int k = 1; k < 3; k++) if (c[k] < c[first]) first = k;
    triKey key;
    for (int k = 0; k < 3; k++) for (int d = 0; d < 3; d++) key[3 * k + d] = c[(first + k) % 3][d];
    s.insert(key);
  }
  return s;
}

double endPlane(const kanelLabel_t & l) { return l.centre[l.axis] + (l.endHigh ? -GAP : GAP); }

} // namespace

TEST_CASE("kanel engrave: the engraved bar is watertight in every orientation and length", "[kanel][engrave]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const unsigned int trans = gt.getSymmetries()->getNumTransformationsMirror();

  for (int number : { 2, 24, 824, 6824, 12345 })
    for (int L : { 6, 8 })
      for (unsigned int t = 0; t < trans; t++) {
        auto v = bar(gt, L, 0);
        REQUIRE(v->transform(t));
        const kanelLabel_t lab = kanelLabelPlacement(v.get());
        REQUIRE(lab.applicable);

        cubeMesh::mesh_s m = meshOf(*v);
        REQUIRE(watertight(m));
        const double before = volume(m);
        std::string err;
        INFO("number " << number << " L " << L << " transformation " << t << ": " << err);
        REQUIRE(engraveKanel(m, lab, number, 0.1, err));
        REQUIRE(watertight(m));
        REQUIRE(volume(m) < before);
      }
}

TEST_CASE("kanel engrave: the volume taken out is the area of the digits times the depth", "[kanel][engrave]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int number : { 1, 2, 6, 9, 24, 824, 911, 6824, 12345, 99999 })
    for (double depth : { 0.05, 0.1, 0.3 })
      for (int axis = 0; axis < 3; axis++) {
        auto v = bar(gt, 6, axis);
        const kanelLabel_t lab = kanelLabelPlacement(v.get());
        cubeMesh::mesh_s m = meshOf(*v);
        const double before = volume(m);
        std::string err;
        INFO("number " << number << " depth " << depth << " axis " << axis << ": " << err);
        REQUIRE(engraveKanel(m, lab, number, depth, err));
        const double want = inkArea(number) * KANEL_ENGRAVE_SIZE * KANEL_ENGRAVE_SIZE * depth;
        REQUIRE_THAT(before - volume(m), Catch::Matchers::WithinAbs(want, 1e-9));
      }
}

TEST_CASE("kanel engrave: the digits are cut where the flat label draws them, and not mirrored", "[kanel][engrave]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const double depth = 0.1;

  for (int axis = 0; axis < 3; axis++)
    for (unsigned int t : { 0u, 5u, 17u, 30u, 47u }) {
      auto v = bar(gt, 6, axis);
      REQUIRE(v->transform(t));
      const kanelLabel_t lab = kanelLabelPlacement(v.get());
      cubeMesh::mesh_s m = meshOf(*v);
      std::string err;
      REQUIRE(engraveKanel(m, lab, 2, depth, err));

      const double plane = endPlane(lab);
      const double floorAt = plane + (lab.endHigh ? -depth : depth);
      const int pa = (lab.axis + 1) % 3, pb = (lab.axis + 2) % 3;
      const std::vector<kanelQuad_t> quads = kanelLabelQuads(2);
      REQUIRE_FALSE(quads.empty());

      for (const kanelQuad_t & k : quads) {
        /* a spot inside the rectangle but off its middle: the middle of a cell lies on the
         * diagonal of its two triangles, which a point-in-triangle test cannot decide */
        const double cx = k.x0 + 0.37 * (k.x1 - k.x0), cy = k.y0 + 0.61 * (k.y1 - k.y0);
        const auto p = labelPoint(lab, KANEL_ENGRAVE_SIZE, cx, cy);
        const std::vector<double> lv = levelsAt(m, lab.axis, p[pa], p[pb], plane);
        INFO("axis " << axis << " transformation " << t);
        REQUIRE(lv.size() == 1);
        REQUIRE_THAT(lv[0], Catch::Matchers::WithinAbs(floorAt, 1e-9));

        /* the same spot seen from the other side of the text: it is outside every
         * digit, so the face is there; this fails if the text came out mirrored */
        bool inInk = false;
        for (const kanelQuad_t & o : quads)
          if (-cx > o.x0 && -cx < o.x1 && cy > o.y0 && cy < o.y1) inInk = true;
        if (!inInk) {
          const auto q = labelPoint(lab, KANEL_ENGRAVE_SIZE, -cx, cy);
          const std::vector<double> lq = levelsAt(m, lab.axis, q[pa], q[pb], plane);
          REQUIRE(lq.size() == 1);
          REQUIRE_THAT(lq[0], Catch::Matchers::WithinAbs(plane, 1e-9));
        }
      }
    }
}

TEST_CASE("kanel engrave: everything but the end face stays as it was", "[kanel][engrave]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int L : { 6, 8 }) {
    auto v = bar(gt, L, 1);
    const kanelLabel_t lab = kanelLabelPlacement(v.get());
    cubeMesh::mesh_s m = meshOf(*v);
    const size_t before = m.tris.size() / 3;
    const std::set<triKey> rest = triangleSet(m, true, lab.axis, endPlane(lab));

    std::string err;
    REQUIRE(engraveKanel(m, lab, 824, 0.1, err));
    REQUIRE(m.tris.size() / 3 > before);

    const std::set<triKey> now = triangleSet(m, false, lab.axis, endPlane(lab));
    for (const triKey & k : rest) REQUIRE(now.count(k) == 1);
    /* the two triangles of the plain end face are gone */
    /* a spot of the face outside the digits, off every grid line: still the plain face */
    const std::vector<double> lv = levelsAt(m, lab.axis, lab.centre[(lab.axis + 1) % 3] - 0.9137,
                                            lab.centre[(lab.axis + 2) % 3] - 0.8791, endPlane(lab));
    REQUIRE(lv.size() == 1);
    REQUIRE_THAT(lv[0], Catch::Matchers::WithinAbs(endPlane(lab), 1e-9));
  }
}

TEST_CASE("kanel engrave: a request that cannot be met leaves the mesh as it was", "[kanel][engrave]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 0);
  const kanelLabel_t lab = kanelLabelPlacement(v.get());
  const cubeMesh::mesh_s original = meshOf(*v);

  /* control: the same request, made valid, is accepted, so the refusals below are
   * not just an engraver that refuses everything */
  {
    cubeMesh::mesh_s m = original;
    std::string err;
    REQUIRE(engraveKanel(m, lab, 24, 0.1, err));
  }

  auto refused = [&](const kanelLabel_t & l, int number, double depth, const cubeMesh::mesh_s & src) {
    cubeMesh::mesh_s m = src;
    std::string err;
    const bool ok = engraveKanel(m, l, number, depth, err);
    return !ok && !err.empty() && m.tris == src.tris && m.verts.size() == src.verts.size();
  };

  SECTION("number out of range") {
    REQUIRE(refused(lab, -1, 0.1, original));
    REQUIRE(refused(lab, 100000, 0.1, original));
  }
  SECTION("depth out of range") {
    REQUIRE(refused(lab, 24, 0.0, original));
    REQUIRE(refused(lab, 24, -0.1, original));
    REQUIRE(refused(lab, 24, 1.0, original));
  }
  SECTION("a label that does not apply") {
    kanelLabel_t none = lab;
    none.applicable = false;
    REQUIRE(refused(none, 24, 0.1, original));
  }
  SECTION("an end that is not one plain rectangle") {
    /* the end cell of the bar missing in one corner: the end face is an L */
    auto w = bar(gt, 6, 0);
    w->setState(0, 0, 0, voxel_c::VX_EMPTY);
    REQUIRE(refused(lab, 24, 0.1, meshOf(*w)));
  }
  SECTION("digits that do not fit inside the face") {
    cubeMesh::mesh_s m = original;
    std::string err;
    REQUIRE_FALSE(engraveKanel(m, lab, 24, 0.1, err, 2.5));
    REQUIRE(m.tris == original.tris);
  }
}

/* ---- the engraving in the polyhedron the 3D view and the STL export use ---- */

#include "lib/cubepoly.h"
#include "halfedge/polyhedron.h"
#include "halfedge/volume.h"

namespace {

const double VIEW_GAP = 0.02, VIEW_BEVEL = 0.05;

std::unique_ptr<Polyhedron> polyOf(const voxel_c & v, kanelEngraving_t * e) {
  std::string err;
  std::unique_ptr<Polyhedron> p(cubePolyhedron(v, VIEW_GAP, VIEW_BEVEL, true, err, e));
  REQUIRE(p);
  return p;
}

int axisFaces(const Polyhedron & p) {
  int n = 0;
  for (int i = 0; i < p.numFaces(); i++) if (p.face(i)->_fb_face >= 0) n++;
  return n;
}

} // namespace

TEST_CASE("kanel engrave poly: without a request the surface is the same as before", "[kanel][engrave][poly]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 0);
  const cubeMesh::mesh_s m = meshOf(*v);

  auto plain = polyOf(*v, nullptr);
  REQUIRE(plain->numFaces() == (int)(m.tris.size() / 3));
  REQUIRE(plain->numHoles() == 0);

  /* a request on a shape that is no burr bar changes nothing and says nothing */
  auto cube = makeVoxel(gt, 3, 3, 3);
  cube->setAll(voxel_c::VX_FILLED);
  kanelEngraving_t e;
  e.number = 24;
  auto none = polyOf(*cube, &e);
  auto cubePlain = polyOf(*cube, nullptr);
  REQUIRE_FALSE(e.applied);
  REQUIRE(e.note.empty());
  REQUIRE(none->numFaces() == cubePlain->numFaces());
  REQUIRE(none->numVertices() == cubePlain->numVertices());
}

TEST_CASE("kanel engrave poly: the number is cut into the end the label names, in every placement", "[kanel][engrave][poly]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const unsigned int trans = gt.getSymmetries()->getNumTransformationsMirror();

  for (int L : { 6, 8 })
    for (unsigned int t = 0; t < trans; t++) {
      auto v = bar(gt, L, 0);
      REQUIRE(v->transform(t));
      const kanelLabel_t lab = kanelLabelPlacement(v.get());
      REQUIRE(lab.applicable);

      auto plain = polyOf(*v, nullptr);
      kanelEngraving_t e;
      e.number = 824; e.depth = 0.1;
      auto cut = polyOf(*v, &e);
      INFO("L " << L << " transformation " << t << " note: " << e.note);
      REQUIRE(e.applied);
      REQUIRE(e.note.empty());

      /* the same engraving as on the bare mesh, so the polyhedron has what the mesh has */
      cubeMesh::mesh_s m = meshOf(*v);
      std::string err;
      REQUIRE(engraveKanel(m, lab, 824, 0.1, err));
      REQUIRE(cut->numFaces() == (int)(m.tris.size() / 3));
      REQUIRE(cut->numHoles() == 0);
      REQUIRE(cut->numHalfEdges() == 3 * cut->numFaces());

      /* the volume taken out: the ink area times the depth */
      const double want = inkArea(824) * KANEL_ENGRAVE_SIZE * KANEL_ENGRAVE_SIZE * 0.1;
      REQUIRE_THAT((double)volume(*plain) - (double)volume(*cut), Catch::Matchers::WithinAbs(want, 2e-3));

      /* the floor of the cut is on the end the label names: vertices at its depth exist
       * on that end, and none at the same depth on the other end */
      const double plane = endPlane(lab), floorAt = plane + (lab.endHigh ? -0.1 : 0.1);
      const double otherPlane = (lab.endHigh ? lab.centre[lab.axis] - L : lab.centre[lab.axis] + L) + (lab.endHigh ? GAP : -GAP);
      int onFloor = 0, onOtherFloor = 0;
      for (int i = 0; i < cut->numVertices(); i++) {
        const double h = cut->vertex(i)->position()[lab.axis];
        if (std::fabs(h - floorAt) < 1e-4) onFloor++;
        if (std::fabs(h - (otherPlane + (lab.endHigh ? 0.1 : -0.1))) < 1e-4) onOtherFloor++;
      }
      REQUIRE(onFloor > 0);
      REQUIRE(onOtherFloor == 0);
    }
}

TEST_CASE("kanel engrave poly: the number given is the one written, not the shape's own", "[kanel][engrave][poly]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 1);
  auto plain = polyOf(*v, nullptr);

  /* the same bar, two numbers: the cut has the area of the number that was asked for */
  for (int number : { 24, 911 }) {
    kanelEngraving_t e;
    e.number = number; e.depth = 0.2;
    auto cut = polyOf(*v, &e);
    REQUIRE(e.applied);
    const double want = inkArea(number) * KANEL_ENGRAVE_SIZE * KANEL_ENGRAVE_SIZE * 0.2;
    REQUIRE_THAT((double)volume(*plain) - (double)volume(*cut), Catch::Matchers::WithinAbs(want, 2e-3));
  }
}

TEST_CASE("kanel engrave poly: the faces keep a payload the 3D view can use", "[kanel][engrave][poly]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 2);
  auto plain = polyOf(*v, nullptr);
  kanelEngraving_t e;
  e.number = 824;
  auto cut = polyOf(*v, &e);
  REQUIRE(e.applied);

  /* every face names a cell of the voxel space */
  for (int i = 0; i < cut->numFaces(); i++) {
    REQUIRE(cut->face(i)->_fb_index < v->getX() * v->getY() * v->getZ());
  }
  /* the two triangles of the plain end face are the only axis faces that went; what was
   * made for the cut is flagged like a bevel, not as a side of a cell */
  REQUIRE(axisFaces(*cut) == axisFaces(*plain) - 2);
}

TEST_CASE("kanel engrave poly: the floor of the cut is flagged so the 3D view can darken it", "[kanel][engrave][poly][floor]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  const unsigned int trans = gt.getSymmetries()->getNumTransformationsMirror();

  for (int L : { 6, 8 })
    for (unsigned int t : { 0u, 7u, 23u, 41u }) {
      if (t >= trans) continue;
      auto v = bar(gt, L, 0);
      REQUIRE(v->transform(t));
      const kanelLabel_t lab = kanelLabelPlacement(v.get());
      REQUIRE(lab.applicable);
      INFO("L " << L << " transformation " << t);

      /* nothing is flagged on a plain surface */
      auto plain = polyOf(*v, nullptr);
      for (int i = 0; i < plain->numFaces(); i++) REQUIRE((plain->face(i)->_flags & FF_ENGRAVE_FLOOR) == 0);

      kanelEngraving_t e;
      e.number = 824; e.depth = 0.1;
      auto cut = polyOf(*v, &e);
      REQUIRE(e.applied);

      const double floorAt = endPlane(lab) + (lab.endHigh ? -0.1 : 0.1);
      double area = 0;
      int flagged = 0;
      for (int i = 0; i < cut->numFaces(); i++) {
        const Face * f = cut->face(i);
        if (!(f->_flags & FF_ENGRAVE_FLOOR)) continue;
        flagged++;
        Face::const_edge_circulator c = f->begin();
        Vector3Df p[3];
        for (int k = 0; k < 3; k++, ++c) {
          p[k] = (*c)->dst()->position();
          /* on the floor plane ... */
          REQUIRE(std::fabs(p[k][lab.axis] - floorAt) < 1e-4);
        }
        /* ... looking out of the bar's end */
        REQUIRE((f->normal()[lab.axis] > 0) == lab.endHigh);
        Vector3Df cr = (p[1] - p[0]).crossProduct(p[2] - p[0]);
        area += 0.5 * cr.module();
      }
      /* and it is all of the floor: the ink area */
      REQUIRE(flagged > 0);
      REQUIRE_THAT(area, Catch::Matchers::WithinAbs(inkArea(824) * KANEL_ENGRAVE_SIZE * KANEL_ENGRAVE_SIZE, 2e-3));
    }
}

TEST_CASE("kanel engrave poly: a cut that cannot be made leaves the plain surface and says why", "[kanel][engrave][poly]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 0);
  auto plain = polyOf(*v, nullptr);

  kanelEngraving_t e;
  e.number = 100000;   /* out of range */
  auto p = polyOf(*v, &e);
  REQUIRE_FALSE(e.applied);
  REQUIRE_FALSE(e.note.empty());
  REQUIRE(p->numFaces() == plain->numFaces());

  kanelEngraving_t d;
  d.number = 24; d.depth = 1.5;   /* too deep */
  auto q = polyOf(*v, &d);
  REQUIRE_FALSE(d.applied);
  REQUIRE_FALSE(d.note.empty());
  REQUIRE(q->numFaces() == plain->numFaces());
}

/* ---- what the 3D view asks of the voxel: its STL-style mesh, engraved or not ---- */

TEST_CASE("kanel engrave view: a bar's STL-style mesh comes engraved on request", "[kanel][engrave][view]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (int L : { 6, 8 })
    for (unsigned int t : { 0u, 7u, 23u, 41u }) {
      auto v = bar(gt, L, 0);
      REQUIRE(v->transform(t));

      std::unique_ptr<Polyhedron> plain(v->getSTLMesh());
      std::unique_ptr<Polyhedron> none(v->getSTLMeshEngraved(nullptr));
      REQUIRE(none->numFaces() == plain->numFaces());

      kanelEngraving_t e;
      e.number = 824; e.depth = KANEL_ENGRAVE_DEPTH;
      std::unique_ptr<Polyhedron> cut(v->getSTLMeshEngraved(&e));
      INFO("L " << L << " transformation " << t << " note: " << e.note);
      REQUIRE(e.applied);
      REQUIRE(cut->numFaces() > plain->numFaces());
      REQUIRE(cut->numHoles() == 0);

      /* the same surface the exporter's mesher gives for the same request */
      kanelEngraving_t same;
      same.number = 824; same.depth = KANEL_ENGRAVE_DEPTH;
      std::unique_ptr<Polyhedron> direct(polyOf(*v, &same));
      REQUIRE(cut->numFaces() == direct->numFaces());
      REQUIRE_THAT((double)volume(*cut), Catch::Matchers::WithinAbs((double)volume(*direct), 1e-4));
    }
}

TEST_CASE("kanel engrave view: what is no bar, or no cube grid, comes out as it always did", "[kanel][engrave][view]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto cube = makeVoxel(gt, 3, 3, 3);
  cube->setAll(voxel_c::VX_FILLED);
  kanelEngraving_t e;
  e.number = 24;
  std::unique_ptr<Polyhedron> a(cube->getSTLMesh()), b(cube->getSTLMeshEngraved(&e));
  REQUIRE_FALSE(e.applied);
  REQUIRE(b->numFaces() == a->numFaces());

  gridType_c rh(gridType_c::GT_RHOMBIC);
  auto r = makeVoxel(rh, 4, 4, 4);
  for (unsigned int x = 0; x < 4; x++)
    for (unsigned int y = 0; y < 4; y++)
      for (unsigned int z = 0; z < 4; z++)
        if (r->validCoordinate(x, y, z)) r->setState(x, y, z, voxel_c::VX_FILLED);
  /* a control that means something: the shape has cells, so the mesher really runs */
  REQUIRE(r->countState(voxel_c::VX_FILLED) > 0);
  kanelEngraving_t f;
  f.number = 24;
  std::unique_ptr<Polyhedron> c(r->getSTLMesh()), d(r->getSTLMeshEngraved(&f));
  REQUIRE_FALSE(f.applied);
  REQUIRE(d->numFaces() == c->numFaces());
}

/* ---- the exported STL (spec 004, commit 5) ---- */

#include "stl_reader.h"
#include "lib/stl_0.h"

#include <cstdio>
#include <filesystem>

namespace {

/* parameter numbers of the cube exporter */
const unsigned int P_ENGRAVE = 6, P_DEPTH = 7, P_MINSTROKE = 8;

std::unique_ptr<Polyhedron> exported(stlExporter_0_c & exp, const voxel_c & v) {
  return std::unique_ptr<Polyhedron>(exp.getMesh(v));
}

/* the file the exporter writes, read back; every edge must belong to two triangles */
bool closedSurface(const StlMesh & m) {
  std::map<std::array<long long, 6>, int> edges;
  auto key = [](const float * p) {
    return std::array<long long, 3>{ std::llround(p[0] * 1000.0), std::llround(p[1] * 1000.0), std::llround(p[2] * 1000.0) };
  };
  for (const StlTriangle & t : m.triangles)
    for (int i = 0; i < 3; i++) {
      auto a = key(t.vertex[i]), b = key(t.vertex[(i + 1) % 3]);
      /* a directed edge a->b counts +1, b->a counts -1: a closed, consistently wound surface sums to 0 */
      const bool fwd = a < b;
      std::array<long long, 6> k = fwd ? std::array<long long, 6>{ a[0], a[1], a[2], b[0], b[1], b[2] }
                                       : std::array<long long, 6>{ b[0], b[1], b[2], a[0], a[1], a[2] };
      edges[k] += fwd ? 1 : -1;
    }
  for (auto & e : edges) if (e.second != 0) return false;
  return true;
}

} // namespace

TEST_CASE("kanel stl: the strokes of the digits are as thin as the spec says", "[kanel][stl]") {
  /* the table of spec 004: thinnest stroke in cells, at the size of the label on the face */
  struct { int number; double cells; } rows[] = { { 8, 0.196 }, { 24, 0.140 }, { 824, 0.089 }, { 6824, 0.065 }, { 12345, 0.059 } };
  for (auto & r : rows) {
    INFO("number " << r.number);
    REQUIRE_THAT(kanelThinnestStroke(r.number) * KANEL_ENGRAVE_SIZE, Catch::Matchers::WithinAbs(r.cells, 1e-3));
  }
  REQUIRE(kanelThinnestStroke(-1) == 0);
}

TEST_CASE("kanel stl: the engraving has its own options and is off by default", "[kanel][stl]") {
  stlExporter_0_c exp;
  REQUIRE(exp.numParameters() == 9);
  REQUIRE(exp.getParameter(P_ENGRAVE) == 0);
  REQUIRE(exp.getParameterType(P_ENGRAVE) == stlExporter_c::PAR_TYP_SWITCH);
  REQUIRE(exp.getParameter(P_DEPTH) == KANEL_ENGRAVE_DEPTH);
  REQUIRE(exp.getParameter(P_MINSTROKE) > 0);

  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 0);
  auto off = exported(exp, *v);
  REQUIRE(exp.getNote().empty());

  /* off: exactly the surface cubePolyhedron gives without a request */
  std::string err;
  std::unique_ptr<Polyhedron> plain(cubePolyhedron(*v, exp.getParameter(4) / exp.getParameter(0),
                                                   exp.getParameter(3) / exp.getParameter(0), true, err));
  REQUIRE(plain);
  REQUIRE(off->numFaces() == plain->numFaces());

  exp.setParameter(P_ENGRAVE, 1);
  auto on = exported(exp, *v);
  REQUIRE(on->numFaces() > off->numFaces());
  REQUIRE(on->numHoles() == 0);
}

TEST_CASE("kanel stl: the volume taken out is the number's area times the depth, in the units of the file", "[kanel][stl]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  for (unsigned int t : { 0u, 7u, 23u, 41u }) {
    auto v = bar(gt, 8, 0);
    REQUIRE(v->transform(t));
    const int number = kanelClassify(v.get()).kanel;
    stlExporter_0_c exp;
    exp.setParameter(0, 9);              /* the printed cell: 9 mm */
    auto plain = exported(exp, *v);
    exp.setParameter(P_ENGRAVE, 1);
    exp.setParameter(P_DEPTH, 0.1);
    auto cut = exported(exp, *v);
    INFO("transformation " << t << " number " << number);
    const double want = inkArea(number) * KANEL_ENGRAVE_SIZE * KANEL_ENGRAVE_SIZE * 0.1 * 9 * 9 * 9;
    REQUIRE_THAT((double)volume(*plain) - (double)volume(*cut), Catch::Matchers::WithinAbs(want, want * 2e-3 + 1e-3));
  }
}

TEST_CASE("kanel stl: the file written, read back, is a closed surface with the number cut in", "[kanel][stl]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 2);
  const std::filesystem::path dir = std::filesystem::temp_directory_path() / "btk_engrave_stl";
  std::filesystem::create_directories(dir);
  const std::string plainFile = (dir / "plain.stl").string(), cutFile = (dir / "cut.stl").string();

  for (bool binary : { true, false }) {
    stlExporter_0_c exp;
    exp.setBinaryMode(binary);
    exp.write(plainFile.c_str(), *v);
    exp.setParameter(P_ENGRAVE, 1);
    exp.write(cutFile.c_str(), *v);
    const std::string a = slurp(plainFile), c = slurp(cutFile);
    const StlMesh plain = binary ? readBinaryStl(a) : readAsciiStl(a);
    const StlMesh cut = binary ? readBinaryStl(c) : readAsciiStl(c);
    INFO(std::string(binary ? "binary" : "ascii"));
    REQUIRE(cut.triangles.size() > plain.triangles.size());
    REQUIRE(stlVolume(cut) < stlVolume(plain));
    REQUIRE(stlVolume(cut) > 0);
    if (binary) REQUIRE(closedSurface(cut));
  }
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
}

TEST_CASE("kanel stl: what cannot be engraved is exported plain, with a note", "[kanel][stl]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  stlExporter_0_c exp;
  exp.setParameter(P_ENGRAVE, 1);

  /* no burr bar: nothing to write on */
  auto cube = makeVoxel(gt, 3, 3, 3);
  cube->setAll(voxel_c::VX_FILLED);
  auto got = exported(exp, *cube);
  exp.setParameter(P_ENGRAVE, 0);
  auto plain = exported(exp, *cube);
  REQUIRE(got->numFaces() == plain->numFaces());
  REQUIRE(exp.getNote().empty());   /* the plain run clears the note */
  exp.setParameter(P_ENGRAVE, 1);
  exported(exp, *cube);
  REQUIRE_FALSE(exp.getNote().empty());

  /* a depth that does not fit in the cell: plain surface and a note, not an exception */
  auto v = bar(gt, 6, 0);
  exp.setParameter(P_DEPTH, 1.5);
  auto deep = exported(exp, *v);
  REQUIRE_FALSE(exp.getNote().empty());
  exp.setParameter(P_ENGRAVE, 0);
  REQUIRE(deep->numFaces() == exported(exp, *v)->numFaces());
}

TEST_CASE("kanel stl: a stroke thinner than the minimum is engraved anyway, with a warning", "[kanel][stl]") {
  gridType_c gt(gridType_c::GT_BRICKS);
  auto v = bar(gt, 6, 0);
  const int number = kanelClassify(v.get()).kanel;
  const double stroke = kanelThinnestStroke(number) * KANEL_ENGRAVE_SIZE * 9;   /* mm at a 9 mm cell */

  stlExporter_0_c exp;
  exp.setParameter(0, 9);
  exp.setParameter(P_ENGRAVE, 1);

  exp.setParameter(P_MINSTROKE, stroke * 0.5);
  auto fine = exported(exp, *v);
  REQUIRE(exp.getNote().empty());

  exp.setParameter(P_MINSTROKE, stroke * 2);
  auto thin = exported(exp, *v);
  REQUIRE_FALSE(exp.getNote().empty());
  REQUIRE(thin->numFaces() == fine->numFaces());   /* the same engraving, the user is only told */
}
