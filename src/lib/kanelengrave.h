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
 */
#ifndef __KANELENGRAVE_H__
#define __KANELENGRAVE_H__

#include "cubemesh.h"
#include "kanel.h"

#include <string>

/**
 * The Kanel number sunk into the end face of a bar (spec 004).
 *
 * The cube mesher (cubeMesh::generate) gives the end face of a bar as one flat
 * rectangle of two triangles. engraveKanel() replaces those two triangles by the
 * face with the digits cut out: the digits are rectangles that follow the axes
 * (kanelLabelQuads), so the face is rebuilt on an irregular grid made of their
 * edges. A grid cell that lies inside a digit becomes the floor of the cut, at
 * `depth` below the face, and the cells between floor and face get walls. The rest
 * of the mesh is untouched, and the result stays watertight and outward wound.
 */

/** the number of cells of the face, in cell units, that the whole label takes up */
const double KANEL_ENGRAVE_SIZE = 1.4;

/** how deep the 3D view cuts the number, in cell units */
const double KANEL_ENGRAVE_DEPTH = 0.1;

/**
 * Engrave `number` (0 .. 99999) into the end face that `label` names, in the mesh
 * of the same bar. `label` is what kanelLabelPlacement() gave for the voxel the mesh
 * was made from, so the text reads the same as the flat label of the 3D view.
 * `number` is given apart from label.kanel because a placed mirror piece writes
 * the number of its table row, not the one of its own shape.
 * `depth` is in cell units (0 < depth < 1). The label spans `size` cells.
 *
 * Returns false, with the reason in `err` and the mesh unchanged, when the label
 * is not applicable, the number or the depth is out of range, the end of the mesh
 * is not one plain rectangle, or the digits do not fit inside it.
 *
 * The triangles of the old mesh keep their order and come first; everything made
 * for the engraved face (floor, walls, plain parts of the face) follows. When
 * `firstNew` is given it gets the index of the first of those triangles, counted in
 * triangles (not in indices).
 */
bool engraveKanel(cubeMesh::mesh_s & mesh, const kanelLabel_t & label, int number,
                  double depth, std::string & err, double size = KANEL_ENGRAVE_SIZE,
                  size_t * firstNew = nullptr);

#endif
