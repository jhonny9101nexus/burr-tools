/* see kanelengrave.h */
#include "kanelengrave.h"
#include "kanelglyphs.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

namespace {

typedef std::array<double, 3> P3;

double coordOf(const cubeMesh::vec3 & v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

struct Rect { double a0, b0, a1, b1; };   /* in the two axes across the bar */

/* adds triangles to a mesh, welding their corners with the vertices already there */
class Emitter {
public:
  explicit Emitter(cubeMesh::mesh_s & mesh) : m(mesh) {
    for (size_t i = 0; i < m.verts.size(); i++) index[key(m.verts[i].x, m.verts[i].y, m.verts[i].z)] = (int)i;
  }

  /* the triangle (a, b, c), wound so that its normal points the way `want` does;
   * a triangle without area is dropped */
  void tri(P3 a, P3 b, P3 c, const P3 & want) {
    const P3 u = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, v = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
    const P3 n = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
    const double d = n[0] * want[0] + n[1] * want[1] + n[2] * want[2];
    if (std::fabs(d) < 1e-15) return;
    if (d < 0) std::swap(b, c);
    m.tris.push_back(vertex(a)); m.tris.push_back(vertex(b)); m.tris.push_back(vertex(c));
  }

private:
  typedef std::array<long long, 3> Key;
  static Key key(double x, double y, double z) { return { llround(x * 1e9), llround(y * 1e9), llround(z * 1e9) }; }

  int vertex(const P3 & p) {
    const Key k = key(p[0], p[1], p[2]);
    const auto it = index.find(k);
    if (it != index.end()) return it->second;
    m.verts.push_back({ p[0], p[1], p[2] });
    return index[k] = (int)m.verts.size() - 1;
  }

  cubeMesh::mesh_s & m;
  std::map<Key, int> index;
};

void sortUnique(std::vector<double> & v) {
  std::sort(v.begin(), v.end());
  std::vector<double> out;
  for (double x : v) if (out.empty() || x - out.back() > 1e-7) out.push_back(x);
  v = out;
}

} // namespace

bool engraveKanel(cubeMesh::mesh_s & mesh, const kanelLabel_t & label, int number,
                  double depth, std::string & err, double size, size_t * firstNew)
{
  if (!label.applicable) { err = "la barra no lleva número Känel"; return false; }
  if (number < 0 || number > 99999) { err = "el número Känel está fuera de rango"; return false; }
  if (!(depth > 0 && depth < 1)) { err = "la profundidad del grabado debe estar entre 0 y 1 celda"; return false; }
  if (!(size > 0)) { err = "el tamaño del número debe ser positivo"; return false; }
  const std::vector<kanelQuad_t> quads = kanelLabelQuads(number);
  if (quads.empty()) { err = "el número Känel no tiene cifras"; return false; }

  const int axis = label.axis, pa = (axis + 1) % 3, pb = (axis + 2) % 3;
  const double outward = label.endHigh ? 1.0 : -1.0;

  /* the end plane of the mesh, and the triangles that lie on it */
  double plane = label.endHigh ? -1e300 : 1e300;
  for (const cubeMesh::vec3 & v : mesh.verts) {
    const double c = coordOf(v, axis);
    plane = label.endHigh ? std::max(plane, c) : std::min(plane, c);
  }
  if (mesh.verts.empty() || std::fabs(plane - label.centre[axis]) > 0.5) {
    err = "el número no pertenece a esta malla";
    return false;
  }

  std::vector<size_t> endTris;
  Rect face = { 1e300, 1e300, -1e300, -1e300 };
  double faceArea = 0;
  for (size_t t = 0; t + 2 < mesh.tris.size(); t += 3) {
    const cubeMesh::vec3 * v[3] = { &mesh.verts[mesh.tris[t]], &mesh.verts[mesh.tris[t + 1]], &mesh.verts[mesh.tris[t + 2]] };
    bool flat = true;
    for (int k = 0; k < 3; k++) if (std::fabs(coordOf(*v[k], axis) - plane) > 1e-9) flat = false;
    if (!flat) continue;
    endTris.push_back(t);
    for (int k = 0; k < 3; k++) {
      face.a0 = std::min(face.a0, coordOf(*v[k], pa)); face.a1 = std::max(face.a1, coordOf(*v[k], pa));
      face.b0 = std::min(face.b0, coordOf(*v[k], pb)); face.b1 = std::max(face.b1, coordOf(*v[k], pb));
    }
    faceArea += std::fabs((coordOf(*v[1], pa) - coordOf(*v[0], pa)) * (coordOf(*v[2], pb) - coordOf(*v[0], pb))
                        - (coordOf(*v[2], pa) - coordOf(*v[0], pa)) * (coordOf(*v[1], pb) - coordOf(*v[0], pb))) / 2;
  }
  if (endTris.empty() || std::fabs(faceArea - (face.a1 - face.a0) * (face.b1 - face.b0)) > 1e-9) {
    err = "el extremo de la barra no es un rectángulo liso";
    return false;
  }

  /* the digits, in the two axes across the bar */
  std::vector<Rect> ink;
  Rect win = { 1e300, 1e300, -1e300, -1e300 };
  for (const kanelQuad_t & q : quads) {
    double a[2], b[2];
    const double lx[2] = { q.x0, q.x1 }, ly[2] = { q.y0, q.y1 };
    for (int k = 0; k < 2; k++) {
      P3 p = { label.centre[0], label.centre[1], label.centre[2] };
      p[label.readAxis] += label.readSign * lx[k] * size;
      p[label.upAxis]   += label.upSign   * ly[k] * size;
      a[k] = p[pa]; b[k] = p[pb];
    }
    /* the corners (x0, y0) and (x1, y1) are opposite, so they span the rectangle */
    Rect r = { std::min(a[0], a[1]), std::min(b[0], b[1]), std::max(a[0], a[1]), std::max(b[0], b[1]) };
    ink.push_back(r);
    win.a0 = std::min(win.a0, r.a0); win.a1 = std::max(win.a1, r.a1);
    win.b0 = std::min(win.b0, r.b0); win.b1 = std::max(win.b1, r.b1);
  }
  const double margin = 1e-6;
  if (!(win.a0 > face.a0 + margin && win.a1 < face.a1 - margin && win.b0 > face.b0 + margin && win.b1 < face.b1 - margin)) {
    err = "las cifras no caben en la cara del extremo";
    return false;
  }

  /* an irregular grid from the edges of the digits; a cell is ink or not */
  std::vector<double> as = { win.a0, win.a1 }, bs = { win.b0, win.b1 };
  for (const Rect & r : ink) { as.push_back(r.a0); as.push_back(r.a1); bs.push_back(r.b0); bs.push_back(r.b1); }
  sortUnique(as); sortUnique(bs);
  const int na = (int)as.size() - 1, nb = (int)bs.size() - 1;
  std::vector<char> inInk(na * nb, 0);
  for (int i = 0; i < na; i++)
    for (int j = 0; j < nb; j++) {
      const double ca = (as[i] + as[i + 1]) / 2, cb = (bs[j] + bs[j + 1]) / 2;
      for (const Rect & r : ink)
        if (ca > r.a0 && ca < r.a1 && cb > r.b0 && cb < r.b1) { inInk[i * nb + j] = 1; break; }
    }
  auto isInk = [&](int i, int j) { return i >= 0 && j >= 0 && i < na && j < nb && inInk[i * nb + j]; };

  /* all the changes go to a copy, so that the mesh stays as it was on any failure */
  cubeMesh::mesh_s out;
  out.verts = mesh.verts;
  for (size_t t = 0, e = 0; t + 2 < mesh.tris.size(); t += 3) {
    if (e < endTris.size() && endTris[e] == t) { e++; continue; }
    out.tris.push_back(mesh.tris[t]); out.tris.push_back(mesh.tris[t + 1]); out.tris.push_back(mesh.tris[t + 2]);
  }

  const size_t kept = out.tris.size() / 3;
  Emitter em(out);
  const double floorAt = plane - outward * depth;
  P3 up = { 0, 0, 0 };
  up[axis] = outward;   /* the face and the floor look out of the bar */
  auto pt = [&](double h, double a, double b) { P3 p; p[axis] = h; p[pa] = a; p[pb] = b; return p; };
  auto dir = [&](int ax, double s) { P3 d = { 0, 0, 0 }; d[ax] = s; return d; };

  for (int i = 0; i < na; i++)
    for (int j = 0; j < nb; j++) {
      const double h = inInk[i * nb + j] ? floorAt : plane;
      em.tri(pt(h, as[i], bs[j]), pt(h, as[i + 1], bs[j]), pt(h, as[i + 1], bs[j + 1]), up);
      em.tri(pt(h, as[i], bs[j]), pt(h, as[i + 1], bs[j + 1]), pt(h, as[i], bs[j + 1]), up);
    }

  /* walls between a cell of ink and a cell without it (outside the grid counts as
   * without); a wall looks into the cut, towards the cell of ink */
  for (int i = 0; i < na; i++)
    for (int j = 0; j < nb; j++) {
      if (!inInk[i * nb + j]) continue;
      if (!isInk(i - 1, j)) {
        em.tri(pt(plane, as[i], bs[j]), pt(plane, as[i], bs[j + 1]), pt(floorAt, as[i], bs[j + 1]), dir(pa, 1));
        em.tri(pt(plane, as[i], bs[j]), pt(floorAt, as[i], bs[j + 1]), pt(floorAt, as[i], bs[j]), dir(pa, 1));
      }
      if (!isInk(i + 1, j)) {
        em.tri(pt(plane, as[i + 1], bs[j]), pt(plane, as[i + 1], bs[j + 1]), pt(floorAt, as[i + 1], bs[j + 1]), dir(pa, -1));
        em.tri(pt(plane, as[i + 1], bs[j]), pt(floorAt, as[i + 1], bs[j + 1]), pt(floorAt, as[i + 1], bs[j]), dir(pa, -1));
      }
      if (!isInk(i, j - 1)) {
        em.tri(pt(plane, as[i], bs[j]), pt(plane, as[i + 1], bs[j]), pt(floorAt, as[i + 1], bs[j]), dir(pb, 1));
        em.tri(pt(plane, as[i], bs[j]), pt(floorAt, as[i + 1], bs[j]), pt(floorAt, as[i], bs[j]), dir(pb, 1));
      }
      if (!isInk(i, j + 1)) {
        em.tri(pt(plane, as[i], bs[j + 1]), pt(plane, as[i + 1], bs[j + 1]), pt(floorAt, as[i + 1], bs[j + 1]), dir(pb, -1));
        em.tri(pt(plane, as[i], bs[j + 1]), pt(floorAt, as[i + 1], bs[j + 1]), pt(floorAt, as[i], bs[j + 1]), dir(pb, -1));
      }
    }

  /* a frame from the rectangle of the face to the grid: four trapezoids, each one a fan
   * from its first corner. The side next to the grid takes every grid point on it, and
   * the side on the face takes only the corners, so no edge of the old mesh is split. */
  auto fan = [&](const std::vector<P3> & poly) {
    for (size_t k = 1; k + 1 < poly.size(); k++) em.tri(poly[0], poly[k], poly[k + 1], up);
  };
  {
    std::vector<P3> p = { pt(plane, face.a0, face.b0), pt(plane, face.a1, face.b0) };
    for (int i = na; i >= 0; i--)
      p.push_back(pt(plane, as[i], win.b0));
    fan(p);
  }
  {
    std::vector<P3> p = { pt(plane, face.a1, face.b0), pt(plane, face.a1, face.b1) };
    for (int j = nb; j >= 0; j--)
      p.push_back(pt(plane, win.a1, bs[j]));
    fan(p);
  }
  {
    std::vector<P3> p = { pt(plane, face.a1, face.b1), pt(plane, face.a0, face.b1) };
    for (int i = 0; i <= na; i++)
      p.push_back(pt(plane, as[i], win.b1));
    fan(p);
  }
  {
    std::vector<P3> p = { pt(plane, face.a0, face.b1), pt(plane, face.a0, face.b0) };
    for (int j = 0; j <= nb; j++)
      p.push_back(pt(plane, win.a0, bs[j]));
    fan(p);
  }

  mesh = out;
  if (firstNew) *firstNew = kept;
  return true;
}
