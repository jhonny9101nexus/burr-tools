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
#ifndef __PIECEPALETTE_H__
#define __PIECEPALETTE_H__

#include <string>
#include <vector>

/**
 * A named list of colours (0xRRGGBB) that can be applied to the shapes of a
 * puzzle. Two palettes are built in, "Maderas" and "Clásica"; the others are
 * the ones the user saved, they live in a file next to the configuration file.
 */
struct piecePalette_t {
  std::string name;
  std::vector<unsigned int> colors;
  std::vector<std::string> names;   ///< optional, one name per colour
  bool builtin = false;
};

namespace piecepalette {

  /** the built in palettes followed by the saved ones from `userFile` */
  std::vector<piecePalette_t> load(const std::string & userFile);

  /**
   * Save `p` into `userFile`. A saved palette with the same name is replaced.
   * Built in names are refused. Returns false, when that happens or the file
   * can't be written.
   */
  bool save(const std::string & userFile, const piecePalette_t & p);

  /** the name without characters that would break the file format */
  std::string cleanName(const std::string & name);

  /** true for a name of a built in palette */
  bool isBuiltinName(const std::string & name);

  /** colour i of a palette, starting over when the palette is shorter */
  unsigned int cycled(const piecePalette_t & p, unsigned int i);

  /** the colours used last, newest first, at most maxRecent */
  const unsigned int maxRecent = 10;
  std::vector<unsigned int> loadRecent(const std::string & file);

  /** put `colour` first in the list of recent colours in `file` */
  void pushRecent(const std::string & file, unsigned int colour);
}

#endif
