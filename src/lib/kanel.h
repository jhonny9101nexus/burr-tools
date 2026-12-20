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
#ifndef __KANEL_H__
#define __KANEL_H__

#include <vector>

class voxel_c;
class problem_c;
class assembly_c;

/**
 * Result of a Kanel classification of a 6-piece-burr stick.
 *
 * The Kanel number only describes the 4 inner cells (u=2..5) of a 2x2 bar,
 * it does NOT describe the length of the bar. Always show length too.
 */
struct kanelInfo_t {
  bool applicable;   ///< false, if the shape is not a standard burr bar
  int  kanel;        ///< canonical Kanel number, 1..1024 (0 if not applicable)
  int  mirror;       ///< Kanel number of the X-mirrored piece
  int  length;       ///< bar length in voxels (even, >= 6)
  bool selfMirror;   ///< mirror == kanel
};

/**
 * Classify a shape. Works only for cube grids, 2x2 section bars of
 * length 6 whose end cells are filled. Anything else gives applicable=false.
 */
kanelInfo_t kanelClassify(const voxel_c * v);

/**
 * Where the Kanel number goes on a bar, and how it reads (spec 002).
 *
 * The label is written on the end where the Kanel reading starts (u = 2 of the
 * canonical form, the end of the printed piece's notch for Kanel 2). Seen from
 * outside that end face, "up" of the text is the canonical +z and the text line
 * is read along the canonical -y. All directions are world axes of the voxel
 * space given to kanelLabelPlacement(), with a sign of +1 or -1.
 */
struct kanelLabel_t {
  bool applicable;   ///< same as kanelClassify()
  int  kanel;        ///< canonical Kanel number, same as kanelClassify()
  int  axis;         ///< world axis of the long side of the bar (0, 1 or 2)
  bool endHigh;      ///< the label end is at the high coordinate of that axis
  int  upAxis, upSign;      ///< direction of "up" of the text
  int  readAxis, readSign;  ///< direction in which the text is read
  /** centre of the end face that carries the label, in cell-edge units of the voxel
   *  space (cell (x, y, z) spans x .. x+1, and so on): the 2 x 2 face of the end cell
   *  column, which sticks out of the bar along the label direction */
  float centre[3];
};

/**
 * The label placement of a shape, as it lies in its voxel space (so for a placed
 * piece, pass the already transformed voxel). If the bar has a symmetry that
 * leaves several equal answers, the one on the low end of the axis is returned,
 * and always the same one. Does not change what kanelClassify() returns.
 */
kanelLabel_t kanelLabelPlacement(const voxel_c * v);

/**
 * Canonical Kanel number (1..) for a 16-bit mask of removed inner cells,
 * using the bit map of J. von Kanel.
 */
int kanelFromMask(unsigned int removedMask);

/** Kanel number of the X-mirror (u -> 7-u) of the piece with given mask */
int kanelMirrorFromMask(unsigned int removedMask);

/**
 * One row of the Kanel table of a solution: a shape of the problem that is a
 * classifiable burr bar, and how many pieces of it the solution places.
 */
struct kanelRow_t {
  unsigned int shape;   ///< shape id in the puzzle
  int          kanel;   ///< canonical Kanel number of the shape
  unsigned int count;   ///< pieces of this shape placed in the assembly (>= 1)
};

/**
 * The Kanel rows of one assembly of a problem: one row per shape that has at
 * least one placed piece and that kanelClassify() accepts, sorted by Kanel
 * number and then by shape id. Pieces that are not placed and shapes that are
 * no standard burr bar get no row. The result is empty if there is none.
 */
std::vector<kanelRow_t> kanelRowsOfAssembly(const problem_c & pr, const assembly_c & assm);

#endif
