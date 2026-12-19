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
