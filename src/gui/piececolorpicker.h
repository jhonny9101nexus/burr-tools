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
#ifndef __PIECECOLORPICKER_H__
#define __PIECECOLORPICKER_H__

#include "piecepalette.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/Fl_Double_Window.H>
#pragma GCC diagnostic pop

#include <string>
#include <vector>

class Fl_Choice;
class Fl_Box;
class swatchGrid_c;

/**
 * Colour picker made of swatches, like the ones of Paint or Word: the cells
 * of a palette (with the names of the colours, when it has them), a grid of
 * standard colours and the colours used last. A click on a swatch chooses the
 * colour and closes the window. "Mas colores..." opens the full FLTK chooser.
 * "Automatico" is set apart from the swatches, it gives the shape back its
 * automatic colour.
 */
class pieceColorPicker_c : public Fl_Double_Window {

  std::string paletteFile;
  std::string recentFile;
  bool allowAutomatic;

  int current;     ///< colour shown as the current one, -1 for automatic
  int result;      ///< what was chosen
  bool chosen = false;

  std::vector<piecePalette_t> palettes;
  Fl_Choice * choice = nullptr;
  Fl_Box * hexBox = nullptr;
  Fl_Box * nameBox = nullptr;
  swatchGrid_c * currentSwatch = nullptr;
  swatchGrid_c * paletteGrid = nullptr;
  swatchGrid_c * standardGrid = nullptr;
  swatchGrid_c * recentGrid = nullptr;
  Fl_Box * recentNote = nullptr;

  /* the widgets under the palette grid with their y position for a palette of
   * three rows, and the height of the window for it; they move with the
   * number of rows of the shown palette
   */
  std::vector<std::pair<Fl_Widget *, int>> below;
  int fullHeight = 0;

  void showPalette(void);
  std::string nameOf(unsigned int colour) const;

public:

  pieceColorPicker_c(const char * title, int currentColour, bool withAutomatic,
                     const std::string & paletteFileName, const std::string & recentFileName);

  /** the standard colours of the second grid, 8 columns */
  static std::vector<unsigned int> standardColours(void);

  /**
   * Show the picker. Returns true when the user chose something. `colour` then
   * holds 0xRRGGBB, or -1 for "Automatico". It is not touched otherwise.
   */
  static bool pick(const char * title, int * colour, bool withAutomatic,
                   const std::string & paletteFileName, const std::string & recentFileName);

  void choose(int colour);
  void cb_choice(void);
  void cb_more(void);
  void cb_automatic(void);
  void cb_cancel(void);
};

#endif
