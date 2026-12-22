/* The cube grid's chamfered surface as a halfedge Polyhedron: the lookup
 * mesher's output (cubemesh.h) with the face payload the 3D view and the
 * STL exporter use. Shared by the STL export and the view's STL render
 * style, so both show the same surface. */
#ifndef CUBEPOLY_H
#define CUBEPOLY_H

#include <string>

class voxel_c;
class Polyhedron;

/* Asks cubePolyhedron() to engrave the Kanel number into the end face of the
 * bar (spec 004, see kanelengrave.h), and tells what came of it. */
struct kanelEngraving_t {
  int    number  = 0;       /* in: the number to write (0 .. 99999), for a placed mirror piece
                             * the number of its table row, not of its own shape */
  double depth   = 0.1;     /* in: depth of the cut, in cell units (0 < depth < 1) */
  bool   applied = false;   /* out: the number is engraved in the mesh */
  std::string note;         /* out: why not, when the shape is a bar but the cut failed;
                             * empty when the shape is no burr bar (nothing to engrave) */
};

/* the chamfered surface of the cube-grid shape v, in cell units,
 * finalized: gap g (bodies end up 2g apart), bevel legs r, with or
 * without the interior (concave) chamfers. Returns 0 with a message when
 * the mesher refuses the parameters.
 *
 * With `engraving` the Kanel number is sunk into the end face that
 * kanelLabelPlacement() names for v as it lies (so pass the already placed
 * voxel). A shape that is no burr bar, or a cut that cannot be made, gives
 * the plain surface and `engraving->applied` stays false. */
Polyhedron * cubePolyhedron(const voxel_c & v, double g, double r, bool fills, std::string & err,
                            kanelEngraving_t * engraving = nullptr);

#endif
