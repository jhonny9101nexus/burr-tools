/* BurrTools
 *
 * BurrTools is the legal property of its developers, whose
 * names are listed in the COPYRIGHT file, which is included
 * within the source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */
#include "voxelframe.h"
#include "arcball.h"
#include "viewcube.h"

#include "piececolor.h"
#include "kanellabel.h"
#include "configuration.h"
#include "grideditor.h"
#include "platform.h"

#include "../lib/voxel.h"
#include "../lib/gridtype.h"
#include "../lib/puzzle.h"
#include "../lib/problem.h"
#include "../lib/assembly.h"
#include "../lib/disasmtomoves.h"
#include "../lib/solution.h"
#include "../lib/cubepoly.h"
#include "../lib/kanelengrave.h"

#include "../halfedge/polyhedron.h"

#include <math.h>
#include <algorithm>
#include <vector>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/Fl.H>
#pragma GCC diagnostic pop

#ifdef _WIN32
#include <GL/glext.h>
#endif

#include "gl2ps.h"
#include "theme.h"

/* how much of the face colour the floor of an engraved number keeps */
static const float ENGRAVE_FLOOR_SHADE = 0.55f;

voxelFrame_c::voxelFrame_c(int x,int y,int w,int h) :
  Fl_Gl_Window(x,y,w,h),
  curAssembly(0),
  trans(ScaleRotateTranslate),
  mX1(0), mY1(0), mZ(0), mX2(0), mY2(0),
  markerType(-1),
  size(10), cb(0),
  viewCube(new viewCube_c()),
  homeCb(0),
  homeUser(0),
  colors(pieceColor),
  curStyle(styleVoxel),
  _showCoordinateSystem(false),
  centerX(0.0f), centerY(0.0f), centerZ(0.0f),
  _useLightning(true),
  pickx(-1), picky(-1),
  insideVisible(false)
{
  color(theme::view3D(color()));

  int style = config.renderStyle();
  if (style >= styleVoxel && style <= styleModern)
    curStyle = (renderStyle)style;

  showKanel = config.showKanel();

  Fl::use_high_res_GL(1);
  if (config.rotationMethod() == 0)
    rotater = new arcBall_c(w, h);
  else
    rotater = new method2_c(w, h);
  rotMethod = config.rotationMethod();
};

void voxelFrame_c::setRotaterMethod(int method)
{
  if (method == rotMethod) return;

  delete rotater;

  if (method == 0)
    rotater = new arcBall_c(pixel_w(), pixel_h());
  else
    rotater = new method2_c(pixel_w(), pixel_h());

  rotMethod = method;
}

voxelFrame_c::~voxelFrame_c(void) {
  clearSpaces();
  if (curAssembly) {
    delete curAssembly;
    curAssembly = 0;
  }
  Fl::remove_timeout(cubeAnimCb, this);
  delete rotater;
  delete viewCube;
}

void voxelFrame_c::cubeAnimCb(void * v) {
  static_cast<voxelFrame_c*>(v)->advanceCubeAnim();
}

void voxelFrame_c::advanceCubeAnim() {
  bool moreRot = viewCube && rotater && viewCube->tick(rotater);

  bool morePan = false;
  if (homeAnimating) {
    float t = (float)(Fl::seconds_since(homeAnimStart) / kHomeAnimDuration);
    if (t >= 1.0f) {
      panX = 0; panY = 0; size = homeAnimSize1;
      if (zoomAnimCb) zoomAnimCb(zoomAnimUser, homeAnimSize1);
      homeAnimating = false;
    } else {
      float te = t * t * (3.0f - 2.0f * t);  /* smoothstep */
      panX = homeAnimPanX0 * (1.0 - te);
      panY = homeAnimPanY0 * (1.0 - te);
      size = homeAnimSize0 + (homeAnimSize1 - homeAnimSize0) * te;
      if (zoomAnimCb) zoomAnimCb(zoomAnimUser, size);
      morePan = true;
    }
  }

  redraw();
  if (moreRot || morePan)
    Fl::add_timeout(1.0/60.0, cubeAnimCb, this);
}

void voxelFrame_c::startHomeAnim(double targetSize) {
  homeAnimPanX0 = panX;
  homeAnimPanY0 = panY;
  homeAnimSize0 = size;
  homeAnimSize1 = targetSize;
  homeAnimStart = Fl::now();
  homeAnimating = true;
  Fl::remove_timeout(cubeAnimCb, this);
  Fl::add_timeout(1.0/60.0, cubeAnimCb, this);
}

// this is used to shift one side of the cubes so that they slightly differ
// from the side of the next cube, so that (in case of frames) the sides
// are clearly separated and don't interlock when drawing
#define MY 0.005f

#define SHRINK 0.13

/* draw a triangle, set the normal so that it is orthogonal and pointing away from p the triangle is
 * shrunk so that a new smaller triangle whose sides are 0.2 units from the given one and also
 * moved by MY to the outside along the normal */
static void drawShrinkTriangle(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3)
{

  float v1x = x2-x1;
  float v1y = y2-y1;
  float v1z = z2-z1;
  float v2x = x3-x1;
  float v2y = y3-y1;
  float v2z = z3-z1;

  float nx = v1y*v2z - v1z*v2y;
  float ny = v1z*v2x - v1x*v2z;
  float nz = v1x*v2y - v1y*v2x;

  float l = sqrt(nx*nx+ny*ny+nz*nz);
  nx /= l;
  ny /= l;
  nz /= l;

  float c = sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1)+(z2-z1)*(z2-z1));
  float b = sqrt((x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1));
  float a = sqrt((x2-x3)*(x2-x3)+(y2-y3)*(y2-y3)+(z2-z3)*(z2-z3));

  float cx = x1*a/(a+b+c) + x2*b/(a+b+c) + x3*c/(a+b+c);
  float cy = y1*a/(a+b+c) + y2*b/(a+b+c) + y3*c/(a+b+c);
  float cz = z1*a/(a+b+c) + z2*b/(a+b+c) + z3*c/(a+b+c);

  float s = (a+b+c)/2;
  float r = sqrt(((s-a)*(s-b)*(s-c))/s);

  float p = (r-SHRINK)/r;

  glVertex3f(cx+p*(x1-cx)+MY*nx, cy+p*(y1-cy)+MY*ny, cz+p*(z1-cz)+MY*nz);
  glVertex3f(cx+p*(x2-cx)+MY*nx, cy+p*(y2-cy)+MY*ny, cz+p*(z2-cz)+MY*nz);
  glVertex3f(cx+p*(x3-cx)+MY*nx, cy+p*(y3-cy)+MY*ny, cz+p*(z3-cz)+MY*nz);
}

static void drawShrinkQuadrilateral(float x1a, float y1a, float z1a, float x2a, float y2a, float z2a, float x3a, float y3a, float z3a, float x4a, float y4a, float z4a)
{

  float v1x = x2a-x1a;
  float v1y = y2a-y1a;
  float v1z = z2a-z1a;
  float v2x = x3a-x1a;
  float v2y = y3a-y1a;
  float v2z = z3a-z1a;

  float nx = v1y*v2z - v1z*v2y;
  float ny = v1z*v2x - v1x*v2z;
  float nz = v1x*v2y - v1y*v2x;

  float l = sqrt(nx*nx+ny*ny+nz*nz);
  nx /= l;
  ny /= l;
  nz /= l;

  float x1, y1, z1, x2, y2, z2, x3, y3, z3;
  float px1, py1, pz1, px2, py2, pz2, px3, py3, pz3, px4, py4, pz4;

  {
    x1 = x1a; y1 = y1a; z1 = z1a;
    x2 = x2a; y2 = y2a; z2 = z2a;
    x3 = x3a; y3 = y3a; z3 = z3a;

    float c = sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1)+(z2-z1)*(z2-z1));
    float b = sqrt((x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1));
    float a = sqrt((x2-x3)*(x2-x3)+(y2-y3)*(y2-y3)+(z2-z3)*(z2-z3));

    float cx = x1*a/(a+b+c) + x2*b/(a+b+c) + x3*c/(a+b+c);
    float cy = y1*a/(a+b+c) + y2*b/(a+b+c) + y3*c/(a+b+c);
    float cz = z1*a/(a+b+c) + z2*b/(a+b+c) + z3*c/(a+b+c);

    float s = (a+b+c)/2;
    float r = sqrt(((s-a)*(s-b)*(s-c))/s);

    float p = (r-SHRINK)/r;

    px2 = cx+p*(x2-cx)+MY*nx;
    py2 = cy+p*(y2-cy)+MY*ny;
    pz2 = cz+p*(z2-cz)+MY*nz;
  }

  {
    x1 = x2a; y1 = y2a; z1 = z2a;
    x2 = x3a; y2 = y3a; z2 = z3a;
    x3 = x4a; y3 = y4a; z3 = z4a;

    float c = sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1)+(z2-z1)*(z2-z1));
    float b = sqrt((x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1));
    float a = sqrt((x2-x3)*(x2-x3)+(y2-y3)*(y2-y3)+(z2-z3)*(z2-z3));

    float cx = x1*a/(a+b+c) + x2*b/(a+b+c) + x3*c/(a+b+c);
    float cy = y1*a/(a+b+c) + y2*b/(a+b+c) + y3*c/(a+b+c);
    float cz = z1*a/(a+b+c) + z2*b/(a+b+c) + z3*c/(a+b+c);

    float s = (a+b+c)/2;
    float r = sqrt(((s-a)*(s-b)*(s-c))/s);

    float p = (r-SHRINK)/r;

    px3 = cx+p*(x2-cx)+MY*nx;
    py3 = cy+p*(y2-cy)+MY*ny;
    pz3 = cz+p*(z2-cz)+MY*nz;
  }

  {
    x1 = x3a; y1 = y3a; z1 = z3a;
    x2 = x4a; y2 = y4a; z2 = z4a;
    x3 = x1a; y3 = y1a; z3 = z1a;

    float c = sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1)+(z2-z1)*(z2-z1));
    float b = sqrt((x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1));
    float a = sqrt((x2-x3)*(x2-x3)+(y2-y3)*(y2-y3)+(z2-z3)*(z2-z3));

    float cx = x1*a/(a+b+c) + x2*b/(a+b+c) + x3*c/(a+b+c);
    float cy = y1*a/(a+b+c) + y2*b/(a+b+c) + y3*c/(a+b+c);
    float cz = z1*a/(a+b+c) + z2*b/(a+b+c) + z3*c/(a+b+c);

    float s = (a+b+c)/2;
    float r = sqrt(((s-a)*(s-b)*(s-c))/s);

    float p = (r-SHRINK)/r;

    px4 = cx+p*(x2-cx)+MY*nx;
    py4 = cy+p*(y2-cy)+MY*ny;
    pz4 = cz+p*(z2-cz)+MY*nz;
  }

  {
    x1 = x4a; y1 = y4a; z1 = z4a;
    x2 = x1a; y2 = y1a; z2 = z1a;
    x3 = x2a; y3 = y2a; z3 = z2a;

    float c = sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1)+(z2-z1)*(z2-z1));
    float b = sqrt((x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1));
    float a = sqrt((x2-x3)*(x2-x3)+(y2-y3)*(y2-y3)+(z2-z3)*(z2-z3));

    float cx = x1*a/(a+b+c) + x2*b/(a+b+c) + x3*c/(a+b+c);
    float cy = y1*a/(a+b+c) + y2*b/(a+b+c) + y3*c/(a+b+c);
    float cz = z1*a/(a+b+c) + z2*b/(a+b+c) + z3*c/(a+b+c);

    float s = (a+b+c)/2;
    float r = sqrt(((s-a)*(s-b)*(s-c))/s);

    float p = (r-SHRINK)/r;

    px1 = cx+p*(x2-cx)+MY*nx;
    py1 = cy+p*(y2-cy)+MY*ny;
    pz1 = cz+p*(z2-cz)+MY*nz;
  }

  glVertex3f(px1, py1, pz1);
  glVertex3f(px2, py2, pz2);
  glVertex3f(px3, py3, pz3);

  glVertex3f(px3, py3, pz3);
  glVertex3f(px4, py4, pz4);
  glVertex3f(px1, py1, pz1);
}

static void drawGridRect(double x0, double y0, double z0,
                     double v1x, double v1y, double v1z,
                     double v2x, double v2y, double v2z, int diag) {

  glBegin(GL_LINES);
  glVertex3f(x0, y0, z0); glVertex3f(x0+v1x, y0+v1y, z0+v1z);
  glVertex3f(x0+v1x, y0+v1y, z0+v1z); glVertex3f(x0+v1x+v2x, y0+v1y+v2y, z0+v1z+v2z);
  glVertex3f(x0+v1x+v2x, y0+v1y+v2y, z0+v1z+v2z); glVertex3f(x0+v2x, y0+v2y, z0+v2z);
  glVertex3f(x0+v2x, y0+v2y, z0+v2z); glVertex3f(x0, y0, z0);

  int state1 = 0;
  int state2 = 0;


  float x1 = x0 + v1x;
  float y1 = y0 + v1y;
  float z1 = z0 + v1z;

  float x2 = x0 + v1x;
  float y2 = y0 + v1y;
  float z2 = z0 + v1z;

  float xe = x0 + v2x;
  float ye = y0 + v2y;
  float ze = z0 + v2z;

  while ((fabs(x1 - xe) > 0.01) || (fabs(y1 - ye) > 0.01) || (fabs(z1 - ze) > 0.01)) {
    // v1=(x1, y1, z1) first goes along vector1 =(v1x, v1y, v1z) and then along vector2

    if (state1 == 0) {
      x1 -= v1x/diag;
      y1 -= v1y/diag;
      z1 -= v1z/diag;

      if (((v1x) && (fabs(x1 - x0) < 0.01)) ||
          ((v1y) && (fabs(y1 - y0) < 0.01)) ||
          ((v1z) && (fabs(z1 - z0) < 0.01))) {
        state1 = 1;
      }
    } else {

      x1 += v2x/diag;
      y1 += v2y/diag;
      z1 += v2z/diag;
    }

    if (state2 == 0) {
      x2 += v2x/diag;
      y2 += v2y/diag;
      z2 += v2z/diag;

      if (((v2x) && (fabs(x2 - (x0+v2x+v1x)) < 0.01)) ||
          ((v2y) && (fabs(y2 - (y0+v2y+v1y)) < 0.01)) ||
          ((v2z) && (fabs(z2 - (z0+v2z+v1z)) < 0.01))) {
        state2 = 1;
      }
    } else {

      x2 -= v1x/diag;
      y2 -= v1y/diag;
      z2 -= v1z/diag;
    }

    glVertex3f(x1, y1, z1); glVertex3f(x2, y2, z2);
  }

  glEnd();
}

static void drawGridTriangle(double x0, double y0, double z0,
                         double v1x, double v1y, double v1z,
                         double v2x, double v2y, double v2z, int diag) {

  glBegin(GL_LINES);
  glVertex3f(x0, y0, z0); glVertex3f(x0+v1x, y0+v1y, z0+v1z);
  glVertex3f(x0+v1x, y0+v1y, z0+v1z); glVertex3f(x0+v2x, y0+v2y, z0+v2z);
  glVertex3f(x0+v2x, y0+v2y, z0+v2z); glVertex3f(x0, y0, z0);

  float x1 = x0;
  float y1 = y0;
  float z1 = z0;

  float x2 = x0;
  float y2 = y0;
  float z2 = z0;

  v1x /= diag;
  v1y /= diag;
  v1z /= diag;

  v2x /= diag;
  v2y /= diag;
  v2z /= diag;

  for (int i = 0; i < diag; i++)
  {
    x1 += v1x;
    y1 += v1y;
    z1 += v1z;

    x2 += v2x;
    y2 += v2y;
    z2 += v2z;

    glVertex3f(x1, y1, z1); glVertex3f(x2, y2, z2);
  }

  glEnd();
}

// this function finds out if a given square is inside the selected region
// this check includes the symmetric and column edit modes
bool inRegion(int x, int y, int z, int x1, int x2, int y1, int y2, int z1, int z2, int sx, int sy, int sz, int mode) {

  if ((x < 0) || (y < 0) || (z < 0) || (x >= sx) || (y >= sy) || (z >= sz)) return false;

  if (mode == 0)
    return (x1 <= x) && (x <= x2) && (y1 <= y) && (y <= y2) && (z1 <= z) && (z <= z2);
  if (mode == gridEditor_c::TOOL_STACK_Y)
    return (x1 <= x) && (x <= x2) && (z1 <= z) && (z <= z2);
  if (mode == gridEditor_c::TOOL_STACK_X)
    return (y1 <= y) && (y <= y2) && (z1 <= z) && (z <= z2);
  if (mode == gridEditor_c::TOOL_STACK_Z)
    return (x1 <= x) && (x <= x2) && (y1 <= y) && (y <= y2);

  if (mode == gridEditor_c::TOOL_STACK_X + gridEditor_c::TOOL_STACK_Y)
    return (((x1 <= x) && (x <= x2)) || ((y1 <= y) && (y <= y2))) && (z1 <= z) && (z <= z2);
  if (mode == gridEditor_c::TOOL_STACK_X + gridEditor_c::TOOL_STACK_Z)
    return (((x1 <= x) && (x <= x2)) || ((z1 <= z) && (z <= z2))) && (y1 <= y) && (y <= y2);
  if (mode == gridEditor_c::TOOL_STACK_Y + gridEditor_c::TOOL_STACK_Z)
    return (((y1 <= y) && (y <= y2)) || ((z1 <= z) && (z <= z2))) && (x1 <= x) && (x <= x2);

  if (mode == gridEditor_c::TOOL_STACK_X + gridEditor_c::TOOL_STACK_Y + gridEditor_c::TOOL_STACK_Z)
    return (((x1 <= x) && (x <= x2) && (y1 <= y) && (y <= y2)) ||
            ((x1 <= x) && (x <= x2) && (z1 <= z) && (z <= z2)) ||
            ((y1 <= y) && (y <= y2) && (z1 <= z) && (z <= z2)));

  if (mode & gridEditor_c::TOOL_MIRROR_X)
    return inRegion(x, y, z, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_X) ||
      inRegion(sx-x-1, y, z, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_X);

  if (mode & gridEditor_c::TOOL_MIRROR_Y)
    return inRegion(x, y, z, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_Y) ||
      inRegion(x, sy-y-1, z, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_Y);

  if (mode & gridEditor_c::TOOL_MIRROR_Z)
    return inRegion(x, y, z, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_Z) ||
      inRegion(x, y, sz-z-1, x1, x2, y1, y2, z1, z2, sx, sy, sz, mode & ~gridEditor_c::TOOL_MIRROR_Z);

  return false;
}





/* draws the geometry of a single shape, the surrounding state and
 * transformation must already be set up
 */
void voxelFrame_c::drawShape(shapeInfo * shape) {

  /* picking in the styles that draw many polygons (the voxel style's
   * rounded mesh, the STL style's chamfered mesh) goes through the flat
   * mesh of the edge-line style, so that a click lands on the same voxel
   * and face as there: those meshes are only looked at, never picked.
   * The flat mesh is not put in the display list (that holds the drawn
   * mesh). */
  bool pickClassic = (pickx >= 0) && (curStyle != styleEdges) && (shape->mode != gridline) && shape->shape;

  if (shape->list && !pickClassic) {

    glCallList(shape->list);

  } else {

    if (config.useDisplayLists() && !pickClassic) {

      shape->list = glGenLists(1);

      if (shape->list)
        glNewList(shape->list, GL_COMPILE_AND_EXECUTE);

    }

    if (pickClassic && !shape->pickPoly)
      shape->pickPoly = shape->shape->getFlatMesh();

    if (!shape->poly)
    {
      shape->polyVar.reset();
      shape->engraved = false;

      if (shape->mode == gridline)
      {
        shape->poly = shape->shape->getWireframeMesh();
      }
      else if (curStyle == styleEdges)
      {
        shape->poly = shape->shape->getFlatMesh();
      }
      else if (curStyle == styleSTL)
      {
        shape->poly = stlMeshOf(shape, showKanel);
      }
      else if (curStyle == styleModern)
      {
        buildModernMeshes(shape, showKanel);
      }
      else
      {
        shape->poly = shape->shape->getDrawingMesh();
      }
    }

    Polyhedron * poly = pickClassic ? shape->pickPoly : shape->poly;

    if (poly)
    {
      // the checker pattern is only for the voxel style, the other styles
      // paint the whole piece in one colour
      bool checker = shape->useChecker && (shape->mode == gridline || curStyle == styleVoxel);
      bool edgeLines = (shape->mode == normal) && (curStyle == styleEdges);

      if (edgeLines)
      {
        // push the faces back a bit so the edge lines don't z-fight with them
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0, 1.0);
      }

      float lr = lightPieceColor(shape->r);
      float lg = lightPieceColor(shape->g);
      float lb = lightPieceColor(shape->b);
      float dr = darkPieceColor(shape->r);
      float dg = darkPieceColor(shape->g);
      float db = darkPieceColor(shape->b);

      if (shape->dim)
      {
        lr = 1 - (1 - lr) * 0.2;
        lg = 1 - (1 - lg) * 0.2;
        lb = 1 - (1 - lb) * 0.2;

        dr = 1 - (1 - dr) * 0.2;
        dg = 1 - (1 - dg) * 0.2;
        db = 1 - (1 - db) * 0.2;
      }

      if (colors == anaglyphColorL || colors == anaglyphColor)
      {
        float tmp;
        tmp = 0.1*lb + 0.3*lr + 0.6*lg;
        tmp = 1-(1-tmp)/3;
        lr = lg = lb = tmp;
        tmp = 0.1*db + 0.3*dr + 0.6*dg;
        tmp = 1-(1-tmp)/3;
        dr = dg = db = tmp;
      }

      for(Polyhedron::const_face_iterator it=poly->fBegin(); it!=poly->fEnd(); ++it)
      {
        const Face* f = *it;

        if (f->hole())
          continue;

        if ((f->_flags & FF_INSIDE_FACE) && !insideVisible)
          continue;

        if (shape->mode == gridline && !((f->_flags & FF_WIREFRAME)))
          continue;

        glPushName(f->_fb_index);
        glPushName(f->_fb_face);

        GLfloat alpha = 1;

        if (f->_flags & FF_INSIDE_FACE)
        {
          glNormal3fv((-f->normal()).getData());
          alpha = 1;
          glEnable(GL_DEPTH_TEST);
        }
        else
        {
          glNormal3fv(f->normal().getData());
          if (insideVisible)
          {
            alpha = 0.1;
            glDisable(GL_DEPTH_TEST);
          }
          else
          {
            alpha = shape->a;
            glEnable(GL_DEPTH_TEST);
          }
        }

        glBegin(GL_TRIANGLES);

        {
          float cr, cg, cb;
          if (   colors == paletteColor
              && f->_color > 0 && f->_color <= palette.size()
              && !(f->_flags & FF_VARIABLE_FACE)) {
            cr = palette[f->_color-1].r; cg = palette[f->_color-1].g; cb = palette[f->_color-1].b;
          } else if (f->_flags & FF_VARIABLE_FACE) {
            cr = cg = cb = 0;
          } else if (f->_flags & FF_COLOR_LIGHT && checker) {
            cr = lr; cg = lg; cb = lb;
          } else {
            cr = dr; cg = dg; cb = db;
          }
          /* the floor of the engraved number: darker than the face so the digits read */
          if (f->_flags & FF_ENGRAVE_FLOOR) {
            cr *= ENGRAVE_FLOOR_SHADE; cg *= ENGRAVE_FLOOR_SHADE; cb *= ENGRAVE_FLOOR_SHADE;
          }
          glColor4f(cr, cg, cb, alpha);
        }

        Face::const_edge_circulator e = f->begin();
        Face::const_edge_circulator sentinel = e;
        ++e;
        Vector3Df start = (*e)->dst()->position();
        ++e;

        do {
          glVertex3fv(start.getData());
          glVertex3fv((*e)->dst()->position().getData());
          ++e;
          glVertex3fv((*e)->dst()->position().getData());
        } while (e != sentinel);

        if (f->_flags & FF_VARIABLE_MARK)
        {
          // draw the variable face
          // TODO, properly draw quadrilaterals (and possibly even more corners, right now only triangles work
          glColor3f(0, 0, 0);
          Face::const_edge_circulator e2 = f->begin();
          float x1 = (*e2)->dst()->position().x();
          float y1 = (*e2)->dst()->position().y();
          float z1 = (*e2)->dst()->position().z();
          ++e2;
          float x2 = (*e2)->dst()->position().x();
          float y2 = (*e2)->dst()->position().y();
          float z2 = (*e2)->dst()->position().z();
          ++e2;
          float x3 = (*e2)->dst()->position().x();
          float y3 = (*e2)->dst()->position().y();
          float z3 = (*e2)->dst()->position().z();
          ++e2;

          if (e2 == f->begin())
            drawShrinkTriangle(x1, y1, z1, x2, y2, z2, x3, y3, z3);
          else
          {
            float x4 = (*e2)->dst()->position().x();
            float y4 = (*e2)->dst()->position().y();
            float z4 = (*e2)->dst()->position().z();

            drawShrinkQuadrilateral(x1, y1, z1, x2, y2, z2, x3, y3, z3, x4, y4, z4);
          }
        }

        glEnd();

        glPopName();
        glPopName();
      }

      if (edgeLines)
      {
        glDisable(GL_POLYGON_OFFSET_FILL);

        // black lines at the edges of the shape, so where 2 faces with
        // different normals meet, coplanar voxel-voxel boundaries get no line.
        // black (and the grey used for dimmed pieces) is not changed by the
        // lighting, so we can leave it enabled
        float e = shape->dim ? 0.8 : 0;
        glColor4f(e, e, e, shape->a);
        glLineWidth(2);
        glBegin(GL_LINES);

        for (int i = 0; i < poly->numHalfEdges(); i++)
        {
          const HalfEdge * he = poly->halfedge(i);
          const HalfEdge * tw = he->twin();

          // draw each edge only once
          if (!tw || tw->index() < i)
            continue;

          const Face * f1 = he->face();
          const Face * f2 = tw->face();

          if (!f1 || !f2 || f1->hole() || f2->hole())
            continue;

          if (f1->normal() * f2->normal() > 0.99)
            continue;

          glVertex3fv(tw->dst()->position().getData());
          glVertex3fv(he->dst()->position().getData());
        }

        glEnd();
        glLineWidth(3);
      }
    }

    if (shape->list && !pickClassic)
      glEndList();

  }
}

/* The translucent layer of the variable voxels in the modern style, above the
 * layers of the pieces. */
static const unsigned int variableLayer = 0xFFFFFFFF;

Polyhedron * voxelFrame_c::stlMeshOf(shapeInfo * shape, bool engrave) {

  shape->engraved = false;

  if (!engrave || !shape->hasLabel)
    return shape->shape->getSTLMesh();

  /* the number of the table row (a placed mirror piece writes its row's number), the
   * end and the reading direction of the piece as it lies */
  kanelEngraving_t e;
  e.number = shape->labelNumber;
  e.depth = KANEL_ENGRAVE_DEPTH;
  Polyhedron * p = shape->shape->getSTLMeshEngraved(&e);
  shape->engraved = e.applied;
  return p;
}

/* The fixed and the variable voxels are meshed as two solids, each from a copy
 * of the shape that holds only those voxels: the bevel mesher takes the filled
 * voxels and would leave the variable ones out. */
void voxelFrame_c::buildModernMeshes(shapeInfo * shape, bool engrave) {

  auto mesh = [](const voxel_c * v) -> Polyhedron * {
    return v->countState(voxel_c::VX_FILLED) ? v->getSTLMesh() : new Polyhedron();
  };

  const voxel_c * vx = shape->shape;

  if (vx->countState(voxel_c::VX_VARIABLE) == 0) {
    shape->poly = vx->countState(voxel_c::VX_FILLED) ? stlMeshOf(shape, engrave) : new Polyhedron();
    return;
  }

  std::unique_ptr<voxel_c> fixed(vx->getGridType()->getVoxel(vx));
  std::unique_ptr<voxel_c> variable(vx->getGridType()->getVoxel(vx));

  for (unsigned int i = 0; i < vx->getXYZ(); i++) {
    if (vx->getState(i) == voxel_c::VX_VARIABLE) {
      fixed->setState(i, voxel_c::VX_EMPTY);
      variable->setState(i, voxel_c::VX_FILLED);
    } else if (vx->getState(i) == voxel_c::VX_FILLED)
      variable->setState(i, voxel_c::VX_EMPTY);
  }

  shape->poly = mesh(fixed.get());
  shape->polyVar.reset(mesh(variable.get()));
}

bool voxelFrame_c::hasVariableLayer(const shapeInfo & s) const {
  // picking uses the flat mesh, which already has the variable voxels
  return curStyle == styleModern && pickx < 0 && s.shape && s.mode == normal &&
    s.shape->countState(voxel_c::VX_VARIABLE) > 0;
}

void voxelFrame_c::drawVariableVoxels(const shapeInfo * shape) const {

  if (!shape->polyVar)
    return;

  const float alpha = std::min(shape->a, 0.5f);

  for (Polyhedron::const_face_iterator it = shape->polyVar->fBegin(); it != shape->polyVar->fEnd(); ++it) {

    const Face * f = *it;

    if (f->hole())
      continue;

    float c[3] = { darkPieceColor(shape->r), darkPieceColor(shape->g), darkPieceColor(shape->b) };

    if (colors == paletteColor && f->_color > 0 && f->_color <= palette.size()) {
      c[0] = palette[f->_color-1].r;
      c[1] = palette[f->_color-1].g;
      c[2] = palette[f->_color-1].b;
    }

    // a lighter tint of the piece's colour, lighter still when dimmed
    for (float & v : c) {
      v = 1 - (1 - v) * 0.75f;
      if (shape->dim) v = 1 - (1 - v) * 0.2f;
    }

    if (colors == anaglyphColor || colors == anaglyphColorL) {
      const float grey = 1 - (1 - (0.3f*c[0] + 0.6f*c[1] + 0.1f*c[2])) / 3;
      c[0] = c[1] = c[2] = grey;
    }

    glColor4f(c[0], c[1], c[2], alpha);
    glNormal3fv(f->normal().getData());

    glBegin(GL_TRIANGLES);

    Face::const_edge_circulator e = f->begin();
    Face::const_edge_circulator sentinel = e;
    ++e;
    Vector3Df start = (*e)->dst()->position();
    ++e;

    do {
      glVertex3fv(start.getData());
      glVertex3fv((*e)->dst()->position().getData());
      ++e;
      glVertex3fv((*e)->dst()->position().getData());
    } while (e != sentinel);

    glEnd();
  }
}

/* A key light with a faint highlight and a weak fill light from the other side,
 * both directional, so that all of a flat face gets one shade. The caller
 * saves and restores the lighting state. */
void voxelFrame_c::setModernLight(void) const {

  const GLfloat none[]        = { 0.0f, 0.0f, 0.0f, 1.0f };
  const GLfloat keyDir[]      = { 0.55f, 0.75f, 0.60f, 0.0f };
  const GLfloat keyAmbient[]  = { 0.26f, 0.26f, 0.26f, 1.0f };
  const GLfloat keyDiffuse[]  = { 0.62f, 0.62f, 0.62f, 1.0f };
  const GLfloat keySpecular[] = { 0.22f, 0.22f, 0.22f, 1.0f };
  const GLfloat fillDir[]     = { -0.7f, -0.2f, 0.6f, 0.0f };
  const GLfloat fillDiffuse[] = { 0.10f, 0.10f, 0.12f, 1.0f };
  const GLfloat white[]       = { 1.0f, 1.0f, 1.0f, 1.0f };

  // the directions are relative to the viewer
  glPushMatrix();
  glLoadIdentity();

  glLightfv(GL_LIGHT1, GL_POSITION, keyDir);
  glLightfv(GL_LIGHT1, GL_AMBIENT, keyAmbient);
  glLightfv(GL_LIGHT1, GL_DIFFUSE, keyDiffuse);
  glLightfv(GL_LIGHT1, GL_SPECULAR, keySpecular);

  glLightfv(GL_LIGHT2, GL_POSITION, fillDir);
  glLightfv(GL_LIGHT2, GL_AMBIENT, none);
  glLightfv(GL_LIGHT2, GL_DIFFUSE, fillDiffuse);
  glLightfv(GL_LIGHT2, GL_SPECULAR, none);
  glEnable(GL_LIGHT2);

  glPopMatrix();

  glMaterialfv(GL_FRONT, GL_SPECULAR, white);
  glMaterialf(GL_FRONT, GL_SHININESS, 24);
}

/* The light gradient behind the pieces. Only on screen: exported pictures have
 * the background chosen in their dialog, and picking and vector export must not
 * see it as geometry. */
void voxelFrame_c::drawModernBackground(void) const {

  if (curStyle != styleModern || cb || pickx >= 0)
    return;

  GLint renderMode;
  glGetIntegerv(GL_RENDER_MODE, &renderMode);
  if (renderMode != GL_RENDER)
    return;

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, 1, 0, 1, -1, 1);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);

  glDisable(GL_LIGHTING);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glDepthMask(GL_FALSE);
  glShadeModel(GL_SMOOTH);

  if (theme::dark()) {

    /* Radial: lighter in the centre, the classic styles' colour at the
     * edges. A grid of quads with a colour per vertex; the distance is
     * measured in the window's own proportions, so the falloff is an
     * ellipse that reaches the edge colour at the middle of each side.
     */
    float centre[3], edge[3];
    theme::modernRadial(centre, edge);

    const int n = 24;
    auto colourAt = [&](int i, int j) {
      float dx = 2.0f * i / n - 1.0f;
      float dy = 2.0f * j / n - 1.0f;
      float t = sqrtf(dx * dx + dy * dy);
      if (t > 1.0f) t = 1.0f;
      t = t * t * (3.0f - 2.0f * t);   // smoothstep
      glColor3f(centre[0] + (edge[0] - centre[0]) * t,
                centre[1] + (edge[1] - centre[1]) * t,
                centre[2] + (edge[2] - centre[2]) * t);
      glVertex2f((float)i / n, (float)j / n);
    };

    for (int j = 0; j < n; j++) {
      glBegin(GL_QUAD_STRIP);
      for (int i = 0; i <= n; i++) {
        colourAt(i, j);
        colourAt(i, j + 1);
      }
      glEnd();
    }

  } else {

    float bottom[3], top[3];
    theme::modernGradient(bottom, top);

    glBegin(GL_QUADS);
    glColor3fv(bottom);
    glVertex2f(0, 0);
    glVertex2f(1, 0);
    glColor3fv(top);
    glVertex2f(1, 1);
    glVertex2f(0, 1);
    glEnd();
  }

  glPopAttrib();

  glPopMatrix();                 // modelview
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
}

/* Dark woods (walnut, wenge) vanish into the dark view. Such a piece gets a
 * grey silhouette: the back faces drawn as lines, hidden by the piece's
 * own front faces everywhere but at its outline, so there are no lines between
 * the cubes. Only in the dark theme and only below 3:1 contrast. The line
 * takes the piece's alpha, so it fades with it while disassembling. Not in
 * the image export (cb), whose background is white or transparent. */
static double outlineLuminance(float r, float g, float b) {
  auto lin = [](double c) { return c <= 0.03928 ? c/12.92 : pow((c+0.055)/1.055, 2.4); };
  return 0.2126*lin(r) + 0.7152*lin(g) + 0.0722*lin(b);
}

void voxelFrame_c::drawOutline(const shapeInfo * shape) const {

  if (pickx >= 0 || cb || !theme::dark() || !shape->poly || shape->mode != normal || shape->dim)
    return;
  if (curStyle == styleEdges)
    return;

  // the vector export reads the primitives back (feedback mode) onto white
  // paper: no outline there either
  GLint renderMode = GL_RENDER;
  glGetIntegerv(GL_RENDER_MODE, &renderMode);
  if (renderMode != GL_RENDER)
    return;

  // the background behind the piece: the centre colour of the modern gradient
  double bg = curStyle == styleModern ? outlineLuminance(0x1B/255.0f, 0x24/255.0f, 0x30/255.0f) : 0;
  if (curStyle != styleModern) {
    unsigned char br, bgc, bb;
    Fl::get_color(theme::view3D(color()), br, bgc, bb);
    bg = outlineLuminance(br/255.0f, bgc/255.0f, bb/255.0f);
  }
  const double lp = outlineLuminance(shape->r, shape->g, shape->b);
  const double hi = lp > bg ? lp : bg, lo = lp > bg ? bg : lp;
  if ((hi + 0.05) / (lo + 0.05) >= 3.0)
    return;

  const Polyhedron * poly = shape->poly;

  glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
  if (_useLightning) glDisable(GL_LIGHTING);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_POLYGON_OFFSET_FILL);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_FRONT);
  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  glLineWidth(2);
  glColor4f(0x8E/255.0f, 0x9A/255.0f, 0xA8/255.0f, shape->a);

  for (Polyhedron::const_face_iterator it = poly->fBegin(); it != poly->fEnd(); ++it) {
    const Face * f = *it;
    if (f->hole() || (f->_flags & FF_INSIDE_FACE))
      continue;
    glBegin(GL_POLYGON);
    Face::const_edge_circulator e = f->begin();
    Face::const_edge_circulator sentinel = e;
    do {
      glVertex3fv((*e)->dst()->position().getData());
      ++e;
    } while (e != sentinel);
    glEnd();
  }

  glPopAttrib();
}

void voxelFrame_c::drawVoxelSpace() {

  const bool modern = (curStyle == styleModern);

  if (modern) {
    glPushAttrib(GL_LIGHTING_BIT);
    setModernLight();
  }

  glShadeModel(GL_FLAT);

  glPushName(0);

  // One pass over the entries. The opaque pass draws the entries with alpha
  // 1, a translucent pass those of the given layer. `overlays` adds the
  // coordinate axes and the 3D cursor, which are colour only.
  auto pass = [&](bool opaque, unsigned int layer, bool overlays) {

    for (unsigned int piece = 0; piece < shapes.size(); piece++) {

      shapeInfo * shape = &shapes[piece];

      if (shape->a == 0)
        continue;
      if (shape->mode == invisible)
        continue;
      if (!shape->shape && !shape->poly)
        continue;

      glLoadName(piece);

      // the modern style's variable voxels are a layer of their own
      const bool variable = !opaque && layer == variableLayer && hasVariableLayer(*shape);

      if (!variable) {
        if (opaque != (shape->a == 1)) continue;
        if (!opaque && shape->layer != layer) continue;
      }

      glPushMatrix();

      // the centre of the entry's own bounds, which the first two modes put on
      // the rotation origin. entryBounds() mirrors this chain; keep them in step.
      const float mx = 0.5f*(shape->bboxMin[0] + shape->bboxMax[0]);
      const float my = 0.5f*(shape->bboxMin[1] + shape->bboxMax[1]);
      const float mz = 0.5f*(shape->bboxMin[2] + shape->bboxMax[2]);

      switch(trans) {
      case ScaleRotateTranslate:
        glTranslatef(shape->x, shape->y, shape->z);
        glScalef(shape->scale, shape->scale, shape->scale);
        rotater->addTransform();
        glTranslatef(-mx, -my, -mz);
        break;
      case TranslateRoateScale:
        rotater->addTransform();
        glTranslatef(shape->x, shape->y, shape->z);
        glTranslatef(-mx, -my, -mz);
        glScalef(shape->scale, shape->scale, shape->scale);
        break;
      case CenterTranslateRoateScale:
        rotater->addTransform();
        glTranslatef(shape->x - shape->hot[0], shape->y - shape->hot[1], shape->z - shape->hot[2]);
        glTranslatef(-centerX, -centerY, -centerZ);
        glScalef(shape->scale, shape->scale, shape->scale);
        break;
      default:
        break;
      }

      // the overlays are colour only, they stay out of the depth run
      if (overlays && !variable && _showCoordinateSystem && shape->shape) {
        if (_useLightning) glDisable(GL_LIGHTING);
        glDisable(GL_BLEND);
        glBegin(GL_LINES);
        float cx, cy, cz;
        shape->shape->calculateSize(&cx, &cy, &cz);

        if (colors == anaglyphColor || colors == anaglyphColorL) {
          glColor3f(0.3, 0.3, 0.3); glVertex3f(-1, -1, -1); glVertex3f(cx+1, -1, -1);
          glColor3f(0.6, 0.6, 0.6); glVertex3f(-1, -1, -1); glVertex3f(-1, cy+1, -1);
          glColor3f(0.1, 0.1, 0.1); glVertex3f(-1, -1, -1); glVertex3f(-1, -1, cz+1);
        } else {
          glColor3f(1, 0,    0); glVertex3f(-1, -1, -1); glVertex3f(cx+1, -1, -1);
          glColor3f(0, 0.75, 0); glVertex3f(-1, -1, -1); glVertex3f(-1, cy+1, -1);
          glColor3f(0, 0,    1); glVertex3f(-1, -1, -1); glVertex3f(-1, -1, cz+1);
        }
        glEnd();

#if 0    // if you enable this, the hotspot will be shown as a small cross
        float x = shapes[piece].shape->getHx();
        float y = shapes[piece].shape->getHy();
        float z = shapes[piece].shape->getHz();

        recalcSpaceCoordinates(&x, &y, &z);

        glBegin(GL_LINES);
        glColor3f(0, 1, 0);
        glVertex3f(x-0.2, y, z); glVertex3f(x+0.2, y, z);
        glVertex3f(x, y-0.2, z); glVertex3f(x, y+0.2, z);
        glVertex3f(x, y, z-0.2); glVertex3f(x, y, z+0.2);
        glEnd();
#endif

        if (_useLightning) glEnable(GL_LIGHTING);
        glEnable(GL_BLEND);
      }

      if (variable)
        drawVariableVoxels(shape);
      else {
        drawShape(shape);
        drawOutline(shape);
        if (overlays)
          drawKanelLabel(shape);
      }

      // the marker should be only active, when only one shape is there
      // otherwise it's drawn for every shape
      if (overlays && !variable && (markerType >= 0) && (mX1 <= mX2) && (mY1 <= mY2))
      {
        if (_useLightning) glDisable(GL_LIGHTING);
        glDisable(GL_BLEND);

        glColor4f(0, 0, 0, 1);

        unsigned int sx = shape->shape->getX();
        unsigned int sy = shape->shape->getY();
        unsigned int sz = shape->shape->getZ();

        std::vector<float> face;

        // draw the cursor, this is done by iterating over all
        // voxels and checking for neighbors, when the current
        // voxel is inside the cursor region and the neighbor isn't,
        // we draw the dividing face
        for (unsigned int x = 0; x < sx; x++)
          for (unsigned int y = 0; y < sy; y++)
            for (unsigned int z = 0; z < sz; z++)
              if (shape->shape->validCoordinate(x, y, z) && inRegion(x, y, z, mX1, mX2, mY1, mY2, mZ, mZ, sx, sy, sz, markerType))
              {
                int nx, ny, nz;
                int n = 0;

                while (shape->shape->getNeighbor(n, 0, x, y, z, &nx, &ny, &nz))
                {
                  if (!inRegion(nx, ny, nz, mX1, mX2, mY1, mY2, mZ, mZ, sx, sy, sz, markerType))
                  {
                    face.clear();
                    shape->shape->getConnectionFace(x, y, z, n, 0, 0, face);

                    if (face.size() == 3*3)
                      drawGridTriangle(face[0], face[1], face[2], face[3]-face[0], face[4]-face[1], face[5]-face[2], face[6]-face[0], face[7]-face[1], face[8]-face[2], 4);
                    else if (face.size() == 4*3)
                      drawGridRect(face[0], face[1], face[2], face[3]-face[0], face[4]-face[1], face[5]-face[2], face[9]-face[0], face[10]-face[1], face[11]-face[2], 4);
                    else
                      printf("oops not implemented face shape for 3D cursor %zu\n", face.size());
                  }

                  n++;
                }
              }

        if (_useLightning) glEnable(GL_LIGHTING);
        glEnable(GL_BLEND);
      }

      glPopMatrix();
    }
  };

  GLboolean colMask[4];
  glGetBooleanv(GL_COLOR_WRITEMASK, colMask);

  // the opaque entries first, with depth
  pass(true, 0, true);

  // The translucent entries follow, layer by layer in ascending order. Each
  // layer is drawn twice over all its entries: first only its depth, then
  // only its colours against that depth. Only the surface nearest to the
  // viewer is blended, so the entries of one layer occlude each other and
  // their own back sides exactly like opaque ones and the layer as a whole
  // shows the scene through. Doing the two steps per entry instead would
  // let an entry drawn later blend over one drawn before it even when it
  // lies behind it.
  //
  // Between layers the depth buffer is put back to the opaque scene, so a
  // higher layer blends over a lower one everywhere instead of being
  // occluded by it: a piece fading out of view is composited over the
  // pieces fading in at the same time, whichever is nearer.
  std::vector<unsigned int> layers;
  for (const shapeInfo & s : shapes)
    if (s.a != 0 && s.mode != invisible && (s.shape || s.poly)) {
      if (s.a != 1)
        layers.push_back(s.layer);
      if (hasVariableLayer(s))
        layers.push_back(variableLayer);
    }
  std::sort(layers.begin(), layers.end());
  layers.erase(std::unique(layers.begin(), layers.end()), layers.end());

  // picking and vector export record every primitive drawn, so they must
  // not see the opaque entries a second time; they get the layers drawn
  // straight after one another
  GLint renderMode;
  glGetIntegerv(GL_RENDER_MODE, &renderMode);

  for (unsigned int i = 0; i < layers.size(); i++) {

    if (i > 0 && renderMode == GL_RENDER) {
      // the clear obeys the depth write mask, which the colour pass of the
      // previous layer left off
      glDepthMask(GL_TRUE);
      glClear(GL_DEPTH_BUFFER_BIT);
      glDisable(GL_CULL_FACE);
      glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
      glDepthFunc(GL_LESS);
      pass(true, 0, true);
    }

    // only draw the surface facing the viewer, otherwise the backsides and
    // insides of the pieces blend through in irregular patches
    glEnable(GL_CULL_FACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    pass(false, layers[i], false);

    glColorMask(colMask[0], colMask[1], colMask[2], colMask[3]);
    glDepthMask(GL_FALSE);
    // the colour fragments have exactly the depth just laid down, so they
    // must pass on equality
    glDepthFunc(GL_LEQUAL);
    pass(false, layers[i], true);
  }

  glPopName();
  glDepthFunc(GL_LESS);
  glDisable(GL_CULL_FACE);
  glDepthMask(GL_TRUE);

  if (modern)
    glPopAttrib();

  if (previewHintKind != 0)
    drawPreviewHint();
}

/* The Kanel number on the end face of a bar, drawn in the entry's own voxel space,
 * so it moves with the piece wherever the transformation chain of drawVoxelSpace()
 * puts it, disassembly animation included. Only drawn for what is on the screen: a
 * vector export (gl2ps records in feedback mode) and picking (selection mode) skip it. */
void voxelFrame_c::drawKanelLabel(const shapeInfo * s) const {

  if (!showKanel || !s->hasLabel || !s->shape || s->mode != normal || s->a <= 0)
    return;

  /* in the styles that cut the number into the mesh it is already there */
  if (s->engraved)
    return;

  GLint renderMode;
  glGetIntegerv(GL_RENDER_MODE, &renderMode);
  if (renderMode != GL_RENDER)
    return;

  const kanelLabel_t & k = s->labelPos;

  float read[3] = { 0, 0, 0 }, up[3] = { 0, 0, 0 }, out[3] = { 0, 0, 0 };
  read[k.readAxis] = (float)k.readSign;
  up[k.upAxis]     = (float)k.upSign;
  out[k.axis]      = k.endHigh ? 1.0f : -1.0f;

  /* the label fills 70 % of the 2 x 2 face; its own box is 1 x 1 */
  const float size = 0.7f * 2.0f;
  const float m[16] = {
    read[0]*size, read[1]*size, read[2]*size, 0,
    up[0]*size,   up[1]*size,   up[2]*size,   0,
    out[0],       out[1],       out[2],       0,
    k.centre[0],  k.centre[1],  k.centre[2],  1
  };

  /* light on a dark piece and dark on a light one, judged on the colour the face
   * really has: lighter for a dimmed piece */
  float c[3] = { lightPieceColor(s->r), lightPieceColor(s->g), lightPieceColor(s->b) };
  if (s->dim)
    for (float & v : c)
      v = 1 - (1 - v) * 0.2f;
  const float ink = kanelLabelIsLight(c[0], c[1], c[2]) ? 0.95f : 0.08f;

  glPushMatrix();
  glMultMatrixf(m);
  kanelLabelDraw(s->labelNumber, ink, ink, ink, s->a);
  glPopMatrix();
}

void voxelFrame_c::setSpaceKanel(unsigned int nr, int number) {
  shapeInfo & s = shapes[nr];
  s.labelPos = kanelLabelPlacement(s.shape);
  s.hasLabel = s.labelPos.applicable && number > 0;
  s.labelNumber = number;
}

void voxelFrame_c::setShowKanel(bool on) {

  if (showKanel != on) {
    showKanel = on;

    /* the styles that cut the number into the mesh need the meshes of the pieces with a
     * number made again (and their display lists); in the others the flat label is
     * drawn on top and nothing has to be rebuilt */
    if (curStyle == styleSTL || curStyle == styleModern) {
      for (unsigned int nr = 0; nr < shapes.size(); nr++) {
        shapeInfo & s = shapes[nr];
        if (!s.shape || !s.hasLabel || s.mode == gridline)
          continue;
        if (s.list) {
          glDeleteLists(s.list, 1);
          s.list = 0;
        }
        if (s.poly) {
          delete s.poly;
          s.poly = 0;
          delete s.pickPoly;
          s.pickPoly = 0;
        }
      }
    }
  }

  redraw();
}

static void drawPreviewArrowHead(const float tip[3], const float dir[3], const float side[3], float size) {
  float back[3] = { tip[0]-dir[0]*size, tip[1]-dir[1]*size, tip[2]-dir[2]*size };
  float sw[3]   = { side[0]*size*0.35f, side[1]*size*0.35f, side[2]*size*0.35f };

  glBegin(GL_TRIANGLES);
  glVertex3f(tip[0], tip[1], tip[2]);
  glVertex3f(back[0]+sw[0], back[1]+sw[1], back[2]+sw[2]);
  glVertex3f(back[0]-sw[0], back[1]-sw[1], back[2]-sw[2]);
  glEnd();
}

float voxelFrame_c::previewHintRadius(void) const {
  if (previewShapeIndex < 0 || (unsigned int)previewShapeIndex >= shapes.size())
    return 1.0f;
  const shapeInfo & s = shapes[previewShapeIndex];
  // deliberately small and capped rather than scaled to the piece's own bounding
  // radius: this is a compact indicator sitting near the origin/rotation axis,
  // not a ring meant to hug the piece's outer surface
  double centre[3], offset[3], radius;
  entryBounds(s, centre, offset, &radius);
  float r = 0.4f*(float)radius + 0.5f;
  return r < 2.0f ? r : 2.0f;
}

/* Sets up the shared GL state (matrix, color-by-axis, line width) for whichever
 * hint drawPreviewHint() dispatches to; color follows the same red/green/blue
 * convention as the coordinate-system overlay, picked by the axis component the
 * change is dominantly along. */
void voxelFrame_c::drawPreviewHint(void) const {

  if (previewShapeIndex < 0 || (unsigned int)previewShapeIndex >= shapes.size())
    return;

  float axis[3] = { previewRotAxis[0], previewRotAxis[1], previewRotAxis[2] };
  float ax = fabsf(axis[0]), ay = fabsf(axis[1]), az = fabsf(axis[2]);

  float r, g, b;
  if (ax >= ay && ax >= az)      { r = 1.0f; g = 0.0f;  b = 0.0f; }
  else if (ay >= ax && ay >= az) { r = 0.0f; g = 0.75f; b = 0.0f; }
  else                            { r = 0.0f; g = 0.0f;  b = 1.0f; }

  // save/restore every bit of fixed-function state this touches (line width, current
  // color, lighting/depth-test enables): voxelFrame_c::draw() relies on glLineWidth(3)
  // being set once and staying put for the coordinate-system axes drawn elsewhere, so
  // hand-restoring only some of these here previously left it at 1 for the rest of
  // the session after the first hover
  glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_CURRENT_BIT);

  glPushMatrix();
  rotater->addTransform();

  if (_useLightning) glDisable(GL_LIGHTING);
  glDisable(GL_DEPTH_TEST);
  glColor4f(r, g, b, 0.95f);
  glLineWidth(6);

  switch (previewHintKind) {
    case 1: drawPreviewRotationArc(); break;
    case 2: drawPreviewStraightArrow(true); break;
    case 3: drawPreviewStraightArrow(false); break;
    default: break;
  }

  glPopMatrix();
  glPopAttrib();
}

void voxelFrame_c::drawPreviewRotationArc(void) const {

  float radius = previewHintRadius();

  // build an orthonormal basis (u, v) spanning the plane perpendicular to the axis
  float axis[3] = { previewRotAxis[0], previewRotAxis[1], previewRotAxis[2] };
  float ref[3] = { 0, 0, 1 };
  if (fabsf(axis[2]) > 0.9f) { ref[0] = 1; ref[1] = 0; ref[2] = 0; }

  float u[3] = {
    ref[1]*axis[2] - ref[2]*axis[1],
    ref[2]*axis[0] - ref[0]*axis[2],
    ref[0]*axis[1] - ref[1]*axis[0]
  };
  float ulen = sqrtf(u[0]*u[0] + u[1]*u[1] + u[2]*u[2]);
  if (ulen < 1e-6f) { u[0] = 1; u[1] = 0; u[2] = 0; ulen = 1; }
  u[0] /= ulen; u[1] /= ulen; u[2] /= ulen;

  float v[3] = {
    axis[1]*u[2] - axis[2]*u[1],
    axis[2]*u[0] - axis[0]*u[2],
    axis[0]*u[1] - axis[1]*u[0]
  };

  float sweepDeg = previewRotAngleDeg;
  if (sweepDeg < 60.0f) sweepDeg = 60.0f;
  if (sweepDeg > 300.0f) sweepDeg = 300.0f;

  const int segs = 32;
  glBegin(GL_LINE_STRIP);
  for (int i = 0; i <= segs; i++) {
    float ang = (sweepDeg*i/segs)*3.1415927f/180.0f;
    float c = cosf(ang), sn = sinf(ang);
    glVertex3f(radius*(c*u[0] + sn*v[0]), radius*(c*u[1] + sn*v[1]), radius*(c*u[2] + sn*v[2]));
  }
  glEnd();

  // arrowhead at the leading edge of the arc, pointing along the sweep direction
  float endAng = sweepDeg*3.1415927f/180.0f;
  float ec = cosf(endAng), es = sinf(endAng);
  float tipDir[3] = { ec*u[0]+es*v[0], ec*u[1]+es*v[1], ec*u[2]+es*v[2] };
  float tanDir[3] = { -es*u[0]+ec*v[0], -es*u[1]+ec*v[1], -es*u[2]+ec*v[2] };
  float tip[3]    = { radius*tipDir[0], radius*tipDir[1], radius*tipDir[2] };

  drawPreviewArrowHead(tip, tanDir, tipDir, radius*0.22f);
}

/* Draws a straight arrow spanning the piece along previewRotAxis: a single
 * arrowhead at the +axis end for a translation nudge, or heads at both ends
 * for a mirror (axis being the mirror plane's normal). */
void voxelFrame_c::drawPreviewStraightArrow(bool doubleHeaded) const {

  float radius = previewHintRadius();
  float axis[3] = { previewRotAxis[0], previewRotAxis[1], previewRotAxis[2] };

  float side[3] = { 0, 0, 1 };
  if (fabsf(axis[2]) > 0.9f) { side[0] = 1; side[1] = 0; side[2] = 0; }
  float cross[3] = {
    side[1]*axis[2] - side[2]*axis[1],
    side[2]*axis[0] - side[0]*axis[2],
    side[0]*axis[1] - side[1]*axis[0]
  };
  float clen = sqrtf(cross[0]*cross[0] + cross[1]*cross[1] + cross[2]*cross[2]);
  if (clen < 1e-6f) { cross[0] = 1; cross[1] = 0; cross[2] = 0; clen = 1; }
  cross[0] /= clen; cross[1] /= clen; cross[2] /= clen;

  float posEnd[3] = { axis[0]*radius, axis[1]*radius, axis[2]*radius };
  float negEnd[3] = { -axis[0]*radius, -axis[1]*radius, -axis[2]*radius };
  float negAxis[3] = { -axis[0], -axis[1], -axis[2] };

  glBegin(GL_LINES);
  glVertex3f(negEnd[0], negEnd[1], negEnd[2]);
  glVertex3f(posEnd[0], posEnd[1], posEnd[2]);
  glEnd();

  drawPreviewArrowHead(posEnd, axis, cross, radius*0.3f);
  if (doubleHeaded)
    drawPreviewArrowHead(negEnd, negAxis, cross, radius*0.3f);
}

void voxelFrame_c::setEntryShape(shapeInfo & s, const voxel_c * vx) {
  s.shape = vx;

  // a voxel space is drawn from its origin out to calculateSize()
  float cx, cy, cz;
  vx->calculateSize(&cx, &cy, &cz);
  s.bboxMin[0] = s.bboxMin[1] = s.bboxMin[2] = 0;
  s.bboxMax[0] = cx;
  s.bboxMax[1] = cy;
  s.bboxMax[2] = cz;

  float hx = vx->getHx(), hy = vx->getHy(), hz = vx->getHz();
  vx->recalcSpaceCoordinates(&hx, &hy, &hz);
  s.hot[0] = hx;
  s.hot[1] = hy;
  s.hot[2] = hz;
}

unsigned int voxelFrame_c::addSpace(const voxel_c * vx) {
  shapeInfo i;

  i.r = i.g = i.b = 1;
  i.a = 1;
  setEntryShape(i, vx);
  i.useChecker = true;

  i.mode = normal;

  i.x = i.y = i.z = 0;
  i.scale = 1;

  i.dim = false;

  i.list = 0;
  i.pickPoly = 0;
  i.poly = 0;

  shapes.push_back(i);

  return shapes.size()-1;
}

void voxelFrame_c::clearSpaces(void) {

  for (unsigned int i = 0; i < shapes.size(); i++) {
    if (shapes[i].list) glDeleteLists(shapes[i].list, 1);
    delete shapes[i].shape;
    if (shapes[i].poly)
      delete shapes[i].poly;
    shapes[i].poly = 0;
    delete shapes[i].pickPoly;
    shapes[i].pickPoly = 0;
  }

  shapes.clear();
  previewShapeIndex = -1;
}

void voxelFrame_c::setSpaceColor(unsigned int nr, float r, float g, float b, float a) {

  shapes[nr].r = r;
  shapes[nr].g = g;
  shapes[nr].b = b;
  shapes[nr].a = a;

  if (shapes[nr].list) {
    glDeleteLists(shapes[nr].list, 1);
    shapes[nr].list = 0;
  }

  redraw();
}

void voxelFrame_c::setSpaceLayer(unsigned int nr, unsigned int layer) {
  shapes[nr].layer = layer;
}

void voxelFrame_c::setSpaceColor(unsigned int nr, float a) {

  if (shapes[nr].a != a) {

    shapes[nr].a = a;

    if (shapes[nr].list) {
      glDeleteLists(shapes[nr].list, 1);
      shapes[nr].list = 0;
    }
  }
}

void voxelFrame_c::setSpacePosition(unsigned int nr, float x, float y, float z, float scale) {

  shapes[nr].shape->recalcSpaceCoordinates(&x, &y, &z);

  shapes[nr].x = x;
  shapes[nr].y = y;
  shapes[nr].z = z;
  shapes[nr].scale = scale;
}

void voxelFrame_c::setDrawingMode(unsigned int nr, drawingMode mode) {

  if (shapes[nr].mode != mode) {
    shapes[nr].mode = mode;

    if (shapes[nr].list) {
      glDeleteLists(shapes[nr].list, 1);
      shapes[nr].list = 0;
    }

    if (shapes[nr].poly)
    {
      delete shapes[nr].poly;
      shapes[nr].poly = 0;
      delete shapes[nr].pickPoly;
      shapes[nr].pickPoly = 0;
    }
  }

  redraw();
}

void voxelFrame_c::setRenderStyle(renderStyle style) {

  if (curStyle == style)
    return;

  curStyle = style;

  for (unsigned int nr = 0; nr < shapes.size(); nr++) {

    // externally supplied meshes (showMesh) have no shape and don't depend on the style
    if (!shapes[nr].shape)
      continue;

    if (shapes[nr].list) {
      glDeleteLists(shapes[nr].list, 1);
      shapes[nr].list = 0;
    }

    // gridline shapes always use the wireframe mesh, no need to recreate those
    if (shapes[nr].poly && shapes[nr].mode != gridline) {
      delete shapes[nr].poly;
      shapes[nr].poly = 0;
      delete shapes[nr].pickPoly;
      shapes[nr].pickPoly = 0;
    }
  }

  redraw();
}

void voxelFrame_c::setColorMode(colorMode color) {
  colors = color;

  for (unsigned int nr = 0; nr < shapes.size(); nr++) {
    if (shapes[nr].list) {
      glDeleteLists(shapes[nr].list, 1);
      shapes[nr].list = 0;
    }
  }

  redraw();
}

void voxelFrame_c::setMarker(int x1, int y1, int x2, int y2, int z, int mT) {
  markerType = mT;
  mX1 = x1;
  mY1 = y1;
  mX2 = x2;
  mY2 = y2;
  mZ = z;
  redraw();
}

void voxelFrame_c::hideMarker(void) {
  markerType = -1;
  redraw();
}

void voxelFrame_c::showNothing(void) {
  clearSpaces();
}

void voxelFrame_c::setInsideVisible(bool on)
{
  insideVisible = on;
  for (unsigned int nr = 0; nr < shapes.size(); nr++) {
    if (shapes[nr].list) {
      glDeleteLists(shapes[nr].list, 1);
      shapes[nr].list = 0;
    }
  }
  redraw();
}

void voxelFrame_c::showSingleShape(const puzzle_c * puz, unsigned int shapeNum) {

  hideMarker();
  clearSpaces();
  unsigned int num = addSpace(puz->getGridType()->getVoxel(puz->getShape(shapeNum)));

  setSpaceColor(num, pieceColorR(shapeNum), pieceColorG(shapeNum), pieceColorB(shapeNum), 1);

  trans = TranslateRoateScale;
  _showCoordinateSystem = true;

  redraw();
}

void voxelFrame_c::showTransformPreview(voxel_c * vx, unsigned int colorIndex, int kind,
                                         float axisX, float axisY, float axisZ, float angleDeg) {

  if (!vx)
    return;

  clearTransformPreview();

  unsigned int num = addSpace(vx);
  setSpaceColor(num, pieceColorR(colorIndex), pieceColorG(colorIndex), pieceColorB(colorIndex), 0.5f);

  previewShapeIndex = num;
  previewHintKind = kind;
  previewRotAxis[0] = axisX;
  previewRotAxis[1] = axisY;
  previewRotAxis[2] = axisZ;
  previewRotAngleDeg = angleDeg;

  redraw();
}

void voxelFrame_c::clearTransformPreview(void) {

  previewHintKind = 0;

  if (previewShapeIndex < 0 || (unsigned int)previewShapeIndex >= shapes.size())
    return;

  shapeInfo & s = shapes[previewShapeIndex];
  if (s.list) glDeleteLists(s.list, 1);
  delete s.shape;
  delete s.poly;
  delete s.pickPoly;
  shapes.erase(shapes.begin() + previewShapeIndex);

  previewShapeIndex = -1;

  redraw();
}

void voxelFrame_c::showMesh(Polyhedron * poly)
{
  hideMarker();
  clearSpaces();

  shapeInfo i;

  i.r = i.g = i.b = 0.5;
  i.a = 1;
  i.shape = 0;
  i.poly = poly;
  i.useChecker = false;

  i.mode = normal;

  // the mesh's bounds are its vertices' bounding box; drawVoxelSpace() centres
  // the entry on them, like every other entry
  const Vector3Df & first = (*poly->vBegin())->position();
  for (int k = 0; k < 3; k++)
    i.bboxMin[k] = i.bboxMax[k] = first[k];
  for (Polyhedron::const_vertex_iterator it=poly->vBegin() ; it!=poly->vEnd() ; ++it)
  {
    const Vector3Df& v = (*it)->position();
    for (int k = 0; k < 3; k++)
    {
      if (v[k] < i.bboxMin[k])
        i.bboxMin[k] = v[k];
      if (v[k] > i.bboxMax[k])
        i.bboxMax[k] = v[k];
    }
  }

  i.x = i.y = i.z = 0;
  i.scale = 1;

  i.dim = false;

  i.list = 0;
  i.pickPoly = 0;

  shapes.push_back(i);

  trans = TranslateRoateScale;
  _showCoordinateSystem = true;

  redraw();
}

void voxelFrame_c::showProblem(const puzzle_c * puz, unsigned int problem, unsigned int selShape) {

  hideMarker();
  clearSpaces();

  if (puz && problem < puz->getNumberOfProblems()) {

    const problem_c * pr = puz->getProblem(problem);

    float diagonal = 1;

    // now find a scaling factor, so that all pieces fit into their square

    // find the biggest piece shape
    for (unsigned int p = 0; p < pr->getNumberOfParts(); p++)
      if (pr->getPartShape(p)->getDiagonal() > diagonal)
        diagonal = pr->getPartShape(p)->getDiagonal();

    // find out how much bigger the result is compared to the shapes
    unsigned int factor;
    if (pr->resultValid()) {

      factor = (int)((sqrt(getResultShape(*pr)->getDiagonal()) + 0.5)/sqrt(diagonal));
    } else
      factor = 1;

    if (factor < 1)
      factor = 1;

    diagonal = sqrt(diagonal);

    // first find out how to arrange the pieces:
    unsigned int square = 2*factor+1;
    while (square * (square-2*factor) < pr->getNumberOfParts()) square++;

    unsigned int num;

    // now place the result shape
    if (pr->resultValid()) {

      num = addSpace(pr->getPuzzle().getGridType()->getVoxel(getResultShape(*pr)));
      setSpaceColor(num,
                            pieceColorR(pr->getResultId()),
                            pieceColorG(pr->getResultId()),
                            pieceColorB(pr->getResultId()), 1);
      setSpacePosition(num,
          0.5* (square*diagonal) * (factor*1.0/square - 0.5),
          0.5* (square*diagonal) * (0.5 - factor*1.0/square), -20, 1.0);
    }

    // now place the selected shape
    if (selShape < puz->getNumberOfShapes()) {

      num = addSpace(puz->getGridType()->getVoxel(puz->getShape(selShape)));
      setSpaceColor(num,
                            pieceColorR(selShape),
                            pieceColorG(selShape),
                            pieceColorB(selShape), 1);
      setSpacePosition(num,
          0.5* (square*diagonal) * (0.5 - 0.5/square),
          0.5* (square*diagonal) * (0.5 - 0.5/square), -20, 0.5);
    }

    // and now the shapes
    int unsigned line = 2*factor;
    int unsigned col = 0;
    for (unsigned int p = 0; p < pr->getNumberOfParts(); p++) {
      num = addSpace(pr->getPuzzle().getGridType()->getVoxel(pr->getPartShape(p)));

      setSpaceColor(num,
                            pieceColorR(pr->getShapeIdOfPart(p)),
                            pieceColorG(pr->getShapeIdOfPart(p)),
                            pieceColorB(pr->getShapeIdOfPart(p)), 1);

      setSpacePosition(num,
                               0.5* (square*diagonal) * ((col+0.5)/square - 0.5),
                               0.5* (square*diagonal) * (0.5 - (line+0.5)/square),
                               -20, 0.5);

      col++;
      if (col == square) {
        col = 0;
        line++;
      }
    }

    trans = ScaleRotateTranslate;
    _showCoordinateSystem = false;
  }
  redraw();
}

void voxelFrame_c::showColors(const puzzle_c * puz, colorMode mode) {

  if (mode == paletteColor) {

    palette.clear();

    for (unsigned int i = 0; i < puz->colorNumber(); i++) {
      unsigned char r, g, b;
      puz->getColor(i, &r, &g, &b);

      colorInfo ci;

      ci.r = r/255.0;
      ci.g = g/255.0;
      ci.b = b/255.0;

      palette.push_back(ci);
    }
    setColorMode(paletteColor);

  } else
    setColorMode(mode);

  redraw();
}

void voxelFrame_c::showAssembly(const problem_c * puz, unsigned int solNum) {

  bt_assert(puz->resultValid());

  if (curAssembly) {
    delete curAssembly;
    curAssembly = 0;
  }

  hideMarker();
  clearSpaces();

  if (puz &&
      (solNum < puz->getNumberOfSavedSolutions())) {

    unsigned int num;

    curAssembly = new assembly_c(puz->getSavedSolution(solNum)->getAssembly());
    const assembly_c * assm = curAssembly;

    unsigned int piece = 0;

    // and now the shapes
    for (unsigned int p = 0; p < puz->getNumberOfParts(); p++)
      for (unsigned int q = 0; q < puz->getPartMaximum(p); q++) {

        if (assm->isPlaced(piece)) {

          voxel_c * vx = puz->getPuzzle().getGridType()->getVoxel(puz->getPartShape(p));

          /* the number of the shape, taken before the piece is turned: a piece that
           * comes out mirrored still gets the number of its table row */
          const kanelInfo_t kanel = kanelClassify(vx);

          bt_assert2(vx->transform(assm->getTransformation(piece)));

          num = addSpace(vx);

          if (kanel.applicable)
            setSpaceKanel(num, kanel.kanel);

          setSpacePosition(num, assm->getX(piece), assm->getY(piece), assm->getZ(piece), 1);

          setSpaceColor(num,
              pieceColorR(puz->getShapeIdOfPart(p), q),
              pieceColorG(puz->getShapeIdOfPart(p), q),
              pieceColorB(puz->getShapeIdOfPart(p), q), 1);

        } else {

          voxel_c * vx = puz->getPuzzle().getGridType()->getVoxel(puz->getPartShape(p));

          num = addSpace(vx);

          setSpacePosition(num, 0, 0, 0, 1);

          setSpaceColor(num, 0);
        }

        piece++;
      }

    /* at the end add an empty voxel space that might be used for intersections */
    num = addSpace(puz->getPuzzle().getGridType()->getVoxel(1, 1, 1, voxel_c::VX_EMPTY));
    setSpacePosition(num, 0, 0, 0, 1);
    setSpaceColor(num, 1, 0, 0, 1);   // bright red
    setDrawingMode(num, invisible);

    float cx, cy, cz;
    getResultShape(*puz)->calculateSize(&cx, &cy, &cz);
    setCenter(cx*0.5, cy*0.5, cz*0.5);
    trans = CenterTranslateRoateScale;
    _showCoordinateSystem = false;
  }

  redraw();
}

void voxelFrame_c::showAssemblerState(const problem_c * puz, const assembly_c * assm) {

  bt_assert(puz->resultValid());

  hideMarker();
  clearSpaces();

  if (puz) {

    unsigned int num;
    unsigned int piece = 0;

    // and now the shapes
    for (unsigned int p = 0; p < puz->getNumberOfParts(); p++)
      for (unsigned int q = 0; q < puz->getPartMaximum(p); q++) {

        if (assm->isPlaced(piece)) {

          voxel_c * vx = puz->getPuzzle().getGridType()->getVoxel(puz->getPartShape(p));

          bt_assert2(vx->transform(assm->getTransformation(piece)));

          num = addSpace(vx);

          setSpacePosition(num, assm->getX(piece), assm->getY(piece), assm->getZ(piece), 1);

          setSpaceColor(num,
              pieceColorR(puz->getShapeIdOfPart(p), q),
              pieceColorG(puz->getShapeIdOfPart(p), q),
              pieceColorB(puz->getShapeIdOfPart(p), q), 1);

        }

        piece++;
      }

    float cx, cy, cz;
    getResultShape(*puz)->calculateSize(&cx, &cy, &cz);
    setCenter(cx*0.5, cy*0.5, cz*0.5);

    trans = CenterTranslateRoateScale;
    _showCoordinateSystem = false;

    num = addSpace(puz->getPuzzle().getGridType()->getVoxel(getResultShape(*puz)));
    setSpaceColor(num,
                        pieceColorR(puz->getResultId()),
                        pieceColorG(puz->getResultId()),
                        pieceColorB(puz->getResultId()), 1);
    setDrawingMode(num, gridline);
  }

  redraw();
}

void voxelFrame_c::showPlacement(const problem_c * puz, unsigned int piece, unsigned char t, int x, int y, int z)
{
  bt_assert(puz->resultValid());

  hideMarker();
  trans = CenterTranslateRoateScale;
  _showCoordinateSystem = false;

  bool placeOnly = true;;

  if (  (shapes.size() != 2)
      || !(*getResultShape(*puz) == *shapes[1].shape)
     )
  {
    // not proper number of shapes in there, letes start from fresh
    clearSpaces();

    placeOnly = false;
  }

  float hx, hy, hz;
  hx = getResultShape(*puz)->getHx();
  hy = getResultShape(*puz)->getHy();
  hz = getResultShape(*puz)->getHz();

  getResultShape(*puz)->recalcSpaceCoordinates(&hx, &hy, &hz);

  float cx, cy, cz;
  getResultShape(*puz)->calculateSize(&cx, &cy, &cz);
  setCenter(cx*0.5-hx, cy*0.5-hy, cz*0.5-hz);

  hx = getResultShape(*puz)->getHx();
  hy = getResultShape(*puz)->getHy();
  hz = getResultShape(*puz)->getHz();

  if (t < puz->getPuzzle().getGridType()->getSymmetries()->getNumTransformationsMirror()) {

    int shape = 0;
    unsigned int p = piece;
    while (p >= puz->getPartMaximum(shape)) {
      p -= puz->getPartMaximum(shape);
      shape++;
    }

    voxel_c * vx = puz->getPuzzle().getGridType()->getVoxel(puz->getPartShape(shape));
    bt_assert2(vx->transform(t));

    // 2 cases, we either add the shape, when we cleared everything
    // or we only place the shape and only remove the openGL list and polyhedron
    if (placeOnly)
    {
      setEntryShape(shapes[0], vx);
      if (shapes[0].list)
      {
        glDeleteLists(shapes[0].list, 1);
        shapes[0].list = 0;
      }
      if (shapes[0].poly)
      {
        delete shapes[0].poly;
        shapes[0].poly = 0;
        delete shapes[0].pickPoly;
        shapes[0].pickPoly = 0;
      }
    }
    else
    {
      bt_assert2(addSpace(vx) == 0);
    }

    setSpacePosition(0, x-hx, y-hy, z-hz, 1);
    setSpaceColor(0,
        pieceColorR(puz->getShapeIdOfPart(shape), p),
        pieceColorG(puz->getShapeIdOfPart(shape), p),
        pieceColorB(puz->getShapeIdOfPart(shape), p), 1);
    setDrawingMode(0, normal);
  }

  // we only need to create the result shape when we cleared everything
  if (!placeOnly)
  {
    bt_assert2(addSpace(puz->getPuzzle().getGridType()->getVoxel(getResultShape(*puz))) == 1);
    setSpaceColor(1,
        pieceColorR(puz->getResultId()),
        pieceColorG(puz->getResultId()),
        pieceColorB(puz->getResultId()), 1);
    setDrawingMode(1, gridline);
  }

  redraw();
}


void voxelFrame_c::updatePositions(piecePositions_c *shifting) {

  for (unsigned int p = 0; p < shapes.size()-1; p++) {
    setSpacePosition(p, shifting->getX(p), shifting->getY(p), shifting->getZ(p), 1);
    setSpaceColor(p, shifting->getA(p));
    setSpaceLayer(p, shifting->fadingOut(p) ? 1 : 0);
  }

  redraw();
}

void voxelFrame_c::updatePositionsOverlap(piecePositions_c *shifting) {

  /* in this case all the positions must be on the raster, so check that first */
  for (unsigned int p = 0; p < shapes.size()-1; p++) {
    if ( (int)(shifting->getX(p)) != shifting->getX(p) ||
         (int)(shifting->getY(p)) != shifting->getY(p) ||
         (int)(shifting->getZ(p)) != shifting->getZ(p)
      ) {
      bt_assert(0);
    }
  }

  /* first find the most negatively valued coordinates */
  int negx = 0;
  int negy = 0;
  int negz = 0;
  for (unsigned int p = 0; p < shapes.size()-1; p++) {

    if (!shifting->getA(p) ||
        fabs(shifting->getX(p)) > 10000 ||
        fabs(shifting->getY(p)) > 10000 ||
        fabs(shifting->getZ(p)) > 10000) continue;

    if ((int)shifting->getX(p) < negx) negx = (int)shifting->getX(p);
    if ((int)shifting->getY(p) < negy) negy = (int)shifting->getY(p);
    if ((int)shifting->getZ(p) < negz) negz = (int)shifting->getZ(p);
  }

  /* now find all the voxels where something overlaps
   * we do this with the last piece within the piece list
   */
  voxel_c * inter = const_cast<voxel_c*>(shapes.rbegin()->shape);
  inter->setAll(voxel_c::VX_EMPTY);

  /* heap allocated rather than on the stack because shapes.size() has no
   * upper bound
   */
  std::vector<bool> involved(shapes.size(), false);

  /* intersect each with everybody */
  for (unsigned int a = 0; a < shapes.size()-2; a++) {

    if (!shifting->getA(a) ||
        fabs(shifting->getX(a)) > 10000 ||
        fabs(shifting->getY(a)) > 10000 ||
        fabs(shifting->getZ(a)) > 10000) continue;

    for (unsigned int b = a+1; b < shapes.size()-1; b++) {

      if (!shifting->getA(b) ||
          fabs(shifting->getX(b)) > 10000 ||
          fabs(shifting->getY(b)) > 10000 ||
          fabs(shifting->getZ(b)) > 10000) continue;

      if (inter->unionintersect(
            shapes[a].shape,
            (int)shifting->getX(a)-negx - shapes[a].shape->getHx(),
            (int)shifting->getY(a)-negy - shapes[a].shape->getHy(),
            (int)shifting->getZ(a)-negz - shapes[a].shape->getHz(),
            shapes[b].shape,
            (int)shifting->getX(b)-negx - shapes[b].shape->getHx(),
            (int)shifting->getY(b)-negy - shapes[b].shape->getHy(),
            (int)shifting->getZ(b)-negz - shapes[b].shape->getHz())) {
        involved[a] = true;
        involved[b] = true;
      }
    }
  }

  /* now there are 2 possibilities */
  if (inter->countState(voxel_c::VX_FILLED) > 0) {

    /* we have some intersection then all involved pieces will be drawn as wireframe
     * not involved pieces will become invisible
     * the intersection piece will be visible
     */

    for (unsigned int p = 0; p < shapes.size()-1; p++) {
      if (involved[p]) {
        setDrawingMode(p, gridline);
      } else {
        setDrawingMode(p, invisible);
      }
    }
    setDrawingMode(shapes.size()-1, normal);
    setSpacePosition(shapes.size()-1, negx, negy, negz, 1);

    if (shapes[shapes.size()-1].list) {
      glDeleteLists(shapes[shapes.size()-1].list, 1);
      shapes[shapes.size()-1].list = 0;
    }

  } else {
    /* no intersection, all pieces are drawn normally
     * interset piece is invisible
     */
    for (unsigned int p = 0; p < shapes.size()-1; p++)
      setDrawingMode(p, normal);

    setDrawingMode(shapes.size()-1, invisible);
  }

  for (unsigned int p = 0; p < shapes.size()-1; p++) {
    setSpacePosition(p, shifting->getX(p), shifting->getY(p), shifting->getZ(p), 1);
    setSpaceColor(p, shifting->getA(p));
    setSpaceLayer(p, shifting->fadingOut(p) ? 1 : 0);
  }

  _showCoordinateSystem = false;

  redraw();
}

void voxelFrame_c::dimStaticPieces(piecePositions_c *shifting) {

  for (unsigned int p = 0; p < shapes.size()-1; p++) {
    if (shapes[p].dim != !shifting->moving(p)) {
      shapes[p].dim = !shifting->moving(p);
      if (shapes[p].list) {
        glDeleteLists(shapes[p].list, 1);
        shapes[p].list = 0;
      }
    }
  }

  redraw();
}

void voxelFrame_c::updateVisibility(PieceVisibility * pcvis) {

  /* savety check, it might be possible to click onto the visibility
   * selector even if no solution is displayed, e.g. when there is no
   * solution, if we then have more pieces on the display as there
   * are blocks in the visibility selector we crash, so if the
   * number of blocks inside the visibility selector is smaller
   * than the number of visible voxel spaces, drop out
   */
  if (pcvis->blockNumber() < shapes.size()-1) return;

  for (unsigned int p = 0; p < shapes.size()-1; p++) {

    switch(pcvis->getVisibility(p)) {
    case 0:
      setDrawingMode(p, normal);
      break;
    case 1:
      setDrawingMode(p, gridline);
      break;
    case 2:
      setDrawingMode(p, invisible);
      break;
    }
  }

  redraw();
}

static void gluPerspective(double fovy, double aspect, double zNear, double zFar) {

  double xmin, xmax, ymin, ymax;
  ymax = zNear * tan(fovy * 3.1415927 / 360.0);
  ymin = -ymax;
  xmin = ymin * aspect;
  xmax = ymax * aspect;
  glFrustum(xmin, xmax, ymin, ymax, zNear, zFar);
}

static void gluPickMatrix(double x, double y, double deltax, double deltay, GLint viewport[4]) {

  glTranslatef((viewport[2]-2*(x-viewport[0]))/deltax,
      (viewport[3]-2*(y-viewport[1]))/deltay, 0);
  glScalef(viewport[2]/deltax, viewport[3]/deltay, 1.0);
}

/* Paint a flat wash over the whole viewport, in window coordinates and
 * with the depth test off, so it covers the scene whatever was drawn.
 * Every piece of state this touches is saved and restored: draw() leaves
 * the matrices and the blend setup configured for the next frame.
 */
static void drawWash(float grey, float alpha) {

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, 1, 0, 1, -1, 1);

  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);

  glDisable(GL_LIGHTING);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glColor4f(grey, grey, grey, alpha);

  glBegin(GL_QUADS);
  glVertex2f(0, 0);
  glVertex2f(1, 0);
  glVertex2f(1, 1);
  glVertex2f(0, 1);
  glEnd();

  glPopAttrib();

  glPopMatrix();                 // modelview
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
}

void voxelFrame_c::draw() {
  draw(true);
}

void voxelFrame_c::draw(bool withViewCube) {

  if (!valid()) {

    GLfloat LightAmbient[]= { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat LightDiffuse[]= { 0.6f, 0.6f, 0.6f, 0.0f };
    GLfloat LightPosition[]= { 700.0f, 200.0f, 700.0f, 1.0f };

    GLfloat AmbientParams[] = {0.1, 0.1, 0.1, 1};
    GLfloat DiffuseParams[] = {0.7, 0.7, 0.7, 0.1};
    GLfloat SpecularParams[] = {0.4, 0.4, 0.4, 0.5};

    glLoadIdentity();
    glViewport(0,0,pixel_w(),pixel_h());

    glEnable(GL_COLOR_MATERIAL);
    glLightfv(GL_LIGHT1, GL_AMBIENT, LightAmbient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, LightDiffuse);
    glLightfv(GL_LIGHT1, GL_POSITION, LightPosition);
    glEnable(GL_LIGHT1);

    glMaterialf(GL_FRONT, GL_SHININESS, 0.5);
    glMaterialfv(GL_FRONT, GL_AMBIENT, AmbientParams);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, DiffuseParams);
    glMaterialfv(GL_FRONT, GL_SPECULAR, SpecularParams);

    glEnable(GL_RESCALE_NORMAL);

    rotater->setBounds(pixel_w(), pixel_h());

    unsigned char r, g, b;
    Fl::get_color(color(), r, g, b);
    glClearColor(r/255.0, g/255.0, b/255.0, 0);

    glShadeModel(GL_FLAT);
    glEnable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(3);

  }

  if (!cb || !cb->PreDraw()) {

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (pickx >= 0) {
      GLint viewport[4];

      glGetIntegerv(GL_VIEWPORT, viewport);
      gluPickMatrix(pickx, picky, 3, 3, viewport);
    }

    // this call has to be identical to the one in image_c::prepareOpenGlImagePart
    double nearPlane, farPlane;
    getNearFar(&nearPlane, &farPlane);
    gluPerspective(15, 1.0*w()/h(), nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);

  }

  if (_useLightning)
    glEnable(GL_LIGHTING);
  else
    glDisable(GL_LIGHTING);

  glPushMatrix();
  glTranslatef(0, 0, -size*2);
  glTranslatef(panX, panY, 0);

  if (colors == anaglyphColor) {
    glPushMatrix();
    glTranslatef(-0.04, 0, 0);
    glRotatef(-1, 0, 1, 0);
    glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawModernBackground();
    drawVoxelSpace();

    glPopMatrix();
    glTranslatef(0.04, 0, 0);
    glRotatef(1, 0, 1, 0);
    glColorMask(GL_FALSE, GL_TRUE, GL_TRUE, GL_TRUE);
  }

  if (colors == anaglyphColorL) {
    glPushMatrix();
    glTranslatef(-0.04, 0, 0);
    glRotatef(-1, 0, 1, 0);
    glColorMask(GL_FALSE, GL_TRUE, GL_TRUE, GL_TRUE);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawModernBackground();
    drawVoxelSpace();

    glPopMatrix();
    glTranslatef(0.04, 0, 0);
    glRotatef(1, 0, 1, 0);
    glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE);
  }

  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  drawModernBackground();
  drawVoxelSpace();

  glPopMatrix();

  if (colors == anaglyphColor || colors == anaglyphColorL) {
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  }

  if (withViewCube && pickx < 0 && !cb && viewCube && config.showViewCube() &&
      w() >= viewCube_c::minimumHostSize() && h() >= viewCube_c::minimumHostSize())
    viewCube->draw(rotater, w(), h(), pixels_per_unit());

  if (_useLightning)
    glEnable(GL_LIGHTING);

  if (cb)
    cb->PostDraw();

  /* The window system dims the main window while a modal sheet is
   * attached to it, but that dim stops at this widget -- FLTK gives every
   * subwindow a child window of its own. Reproduce it here, or the 3D view
   * stays a bright rectangle in an otherwise dimmed window.
   *
   * Deliberately after PostDraw(): that is where image export reads the
   * frame buffer back (imageExport_c::PostDraw -> trEndTile -> glReadPixels),
   * so exported images are captured before the wash goes on and never
   * carry it.
   *
   * Skipped while picking, where pickShape() runs this same function under
   * glRenderMode(GL_SELECT) to find what is under the cursor. The wash is
   * a presentation effect and must never become geometry: a quad covering
   * the whole view would be the nearest thing to the camera in every pick.
   */
  float grey, alpha;
  if (pickx < 0 && platform::modalDimWash(this, &grey, &alpha))
    drawWash(grey, alpha);
}

void voxelFrame_c::resetViewRotation(void) {
  if (rotater)
    rotater->resetRotation();
  resetPan();
}

int voxelFrame_c::handle(int event) {

  // View cube gets first crack at every mouse event before FLTK's default
  // group-dispatch (which can silently absorb FL_MOVE over GL windows).
  if (viewCube && pickx < 0 && config.showViewCube() &&
      w() >= viewCube_c::minimumHostSize() && h() >= viewCube_c::minimumHostSize()) {
    if (event == FL_ENTER)
      return 1;

    viewCube_c::Action a = viewCube->handle(event, rotater, w(), h(), pixels_per_unit());
    if (a == viewCube_c::ACT_HOME) {
      if (homeCb)
        homeCb(this, homeUser);
      else
        resetViewRotation();
      redraw();
      return 1;
    }
    if (a == viewCube_c::ACT_HOME_ANIMATING) {
      /* homeCb (→ goHome() → startHomeAnim) handles pan+zoom; startHomeAnim
       * also kicks the timer.  No-homeCb path falls back to fit size. */
      if (homeCb)
        homeCb(this, homeUser);
      else
        startHomeAnim(computeFitSize());
      redraw();
      return 1;
    }
    if (a == viewCube_c::ACT_ANIMATING) {
      Fl::remove_timeout(cubeAnimCb, this);
      Fl::add_timeout(1.0/60.0, cubeAnimCb, this);
      redraw();
      return 1;
    }
    if (a == viewCube_c::ACT_REDRAW) {
      redraw();
      return 1;
    }
    if (viewCube->isTracking())
      return 1;
    if ((event == FL_MOVE || event == FL_LEAVE) && viewCube->contains(Fl::event_x(), Fl::event_y(), w(), h()))
      return 1;
  }

  if (Fl_Gl_Window::handle(event))
    return 1;

  if (event == FL_MOUSEWHEEL) {
    if (wheelCb)
      wheelCb(wheelUser, Fl::event_dy());
    return 1;
  }

  switch(event) {
  case FL_PUSH:

    if (Fl::event_button() == FL_MIDDLE_MOUSE) {
      panning = true;
      panStartMouseX = Fl::event_x();
      panStartMouseY = Fl::event_y();
      panStartX = panX;
      panStartY = panY;
      return 1;
    }

    if (!Fl::event_state(FL_SHIFT | FL_ALT | FL_CTRL))
      rotater->click(Fl::event_x()*pixels_per_unit(), Fl::event_y()*pixels_per_unit());

    do_callback();

    return 1;

  case FL_DRAG:

    if (panning) {
      // world units visible per pixel at the object's distance from the camera, given the fixed 15 degree fovy
      double worldPerPixel = 2*(2*size)*tan(7.5*3.1415927/180.0)/h();
      panX = panStartX + (Fl::event_x() - panStartMouseX)*worldPerPixel;
      panY = panStartY - (Fl::event_y() - panStartMouseY)*worldPerPixel;
      redraw();
      return 1;
    }

    rotater->drag(Fl::event_x()*pixels_per_unit(), Fl::event_y()*pixels_per_unit());
    redraw();

    do_callback();

    return 1;

  case FL_RELEASE:

    if (panning) {
      panning = false;
      redraw();
      return 1;
    }

    rotater->clack(Fl::event_x()*pixels_per_unit(), Fl::event_y()*pixels_per_unit());
    redraw();
    do_callback();

    return 1;
  }

  return 0;
}

void voxelFrame_c::setSize(double sz) {
  size = sz;
  redraw();
}

double voxelFrame_c::computeFitSize(void) const {

  // matches the fixed 15 degree vertical fovy used by gluPerspective() in draw()
  double tanV = tan(7.5*3.1415927/180.0);
  double aspect = h() > 0 ? (double)w()/h() : 1.0;
  double tanH = tanV*aspect;

  double needed = 1.0;

  for (const shapeInfo & s : shapes) {

    double centre[3], offset[3], radius;
    entryBounds(s, centre, offset, &radius);

    // the centre rotates with the view, so only its distance is known here
    double reach = sqrt(centre[0]*centre[0] + centre[1]*centre[1] + centre[2]*centre[2]) + radius;
    double dx = fabs(offset[0]) + reach;
    double dy = fabs(offset[1]) + reach;

    // the camera-space depth offset sits on top of the outer -size*2 translate
    // in draw(), so it directly reduces (or, if positive, increases) the size
    // needed to frame the entry
    double depthOffset = 0.5*offset[2];

    double sizeForX = dx/(2*tanH) + depthOffset;
    double sizeForY = dy/(2*tanV) + depthOffset;

    if (sizeForX > needed) needed = sizeForX;
    if (sizeForY > needed) needed = sizeForY;
  }

  // a bit of breathing room so pieces aren't crammed against the frustum edges
  return needed*1.15 + 1.0;
}

double voxelFrame_c::computeContentRadius(void) const {

  // straight-line distance from the origin, not the along-view-axis depth: a
  // conservative (i.e. safe, if slightly generous) stand-in for how far each
  // shape's geometry can extend toward or away from the camera, without having
  // to reason about the current view rotation here.
  double r = 1.0;

  for (const shapeInfo & s : shapes) {

    double centre[3], offset[3], radius;
    entryBounds(s, centre, offset, &radius);

    double dist = sqrt(centre[0]*centre[0] + centre[1]*centre[1] + centre[2]*centre[2])
                + sqrt(offset[0]*offset[0] + offset[1]*offset[1] + offset[2]*offset[2])
                + radius;

    if (dist > r) r = dist;
  }

  return r;
}

void voxelFrame_c::entryBounds(const shapeInfo & s, double centre[3], double offset[3], double * radius) const {

  double mid[3], half[3];
  for (int k = 0; k < 3; k++) {
    mid[k]  = 0.5*((double)s.bboxMin[k] + s.bboxMax[k]);
    half[k] = 0.5*((double)s.bboxMax[k] - s.bboxMin[k]);
    centre[k] = 0;
    offset[k] = 0;
  }

  *radius = s.scale*sqrt(half[0]*half[0] + half[1]*half[1] + half[2]*half[2]);

  const double pos[3] = { s.x, s.y, s.z };

  // the same chain as drawVoxelSpace(), read innermost (the geometry) outwards
  switch (trans) {
    case ScaleRotateTranslate:
      // T(pos) S R T(-mid): centred on the rotation origin, moved in camera space
      for (int k = 0; k < 3; k++)
        offset[k] = pos[k];
      break;
    case TranslateRoateScale:
      // R T(pos) T(-mid) S: scaled about its own origin, then centred, then moved
      for (int k = 0; k < 3; k++)
        centre[k] = s.scale*mid[k] - mid[k] + pos[k];
      break;
    case CenterTranslateRoateScale:
      // R T(pos - hot) T(-center) S: no centring, the hotspot and the frame's
      // centre place it
      {
        const double center[3] = { centerX, centerY, centerZ };
        for (int k = 0; k < 3; k++)
          centre[k] = s.scale*mid[k] + pos[k] - s.hot[k] - center[k];
      }
      break;
  }
}

void voxelFrame_c::getNearFar(double * nearPlane, double * farPlane) const {

  double dist = size*2;                    // camera distance, see the -size*2 translate in draw()
  double r = computeContentRadius()*1.15;  // a bit of margin, matching computeFitSize()

  double n = dist - r;
  if (n < 0.1) n = 0.1;

  double f = dist + r + 1.0;
  if (f < n + 1.0) f = n + 1.0;

  *nearPlane = n;
  *farPlane = f;
}

bool voxelFrame_c::pickShape(int x, int y, unsigned int *shape, unsigned long *voxel, unsigned int *face) {

  GLuint sbuffer[500];

  glSelectBuffer(500, sbuffer);
  glRenderMode(GL_SELECT);

  glInitNames();

  pickx = x*pixels_per_unit();
  picky = y*pixels_per_unit();

  draw();

  GLint hits = glRenderMode(GL_RENDER);
  pickx = -1;

  if (hits <= 0) {
    return false;
  }

  int frontHit = -1;

  int pos = 0;

  /* find entry with smallest z */
  for (int i = 0; i < hits; i++) {

    if (sbuffer[pos] == 3)
      if ((frontHit < 0) || (sbuffer[pos+1] < sbuffer[frontHit+1]))
        frontHit = pos;

    pos += 3 + sbuffer[pos];
  }

  if (frontHit < 0) return false;

  if (shape) *shape = sbuffer[frontHit+3];
  if (voxel) *voxel = sbuffer[frontHit+4];
  if (face)  *face  = sbuffer[frontHit+5];

  return true;
}

void voxelFrame_c::exportToVector(const char * fname, VectorFiletype vt) {


#if 0
#if (VFT_PS  != GL2PS_PS  || VFT_EPS != GL2PS_EPS || \
     VFT_TEX != GL2PS_TEX || VFT_PDF != GL2PS_PDF || \
     VFT_SVG != GL2PS_SVG || VFT_PGF != GL2PS_PGF)

#error vector file types dont fit to GL2PS file types
#endif
#endif

  FILE * of = fopen(fname, "wb");
  if (!of)
    return;

  int state = GL2PS_OVERFLOW;
  int bufsize = 0;

  while (state == GL2PS_OVERFLOW) {

    bufsize += 1024*1024;

    gl2psBeginPage("BurrTools", "BurrTools", NULL, vt, GL2PS_BSP_SORT,
        GL2PS_USE_CURRENT_VIEWPORT | GL2PS_OCCLUSION_CULL, GL_RGBA, 0, NULL, 0, 0, 0,
        bufsize, of, fname);

    draw(false);

    state = gl2psEndPage();
  }

  fclose(of);
}

