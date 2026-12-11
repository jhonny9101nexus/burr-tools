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
#ifndef __PIECECOLORWINDOW_H__
#define __PIECECOLORWINDOW_H__

#include "piecepalette.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/Fl_Double_Window.H>
#pragma GCC diagnostic pop

#include <functional>
#include <string>
#include <vector>

class puzzle_c;
class Fl_Choice;
class Fl_Button;
class paletteStrip_c;

/**
 * The window "Colores de las piezas": apply a palette, paint all pieces one
 * colour or two alternating colours, go back to the automatic colours and
 * save the current colours as a palette.
 *
 * The result shapes of the problems are never touched. After every change
 * `changed` is called, so the main window can record an undo step and redraw.
 */
class pieceColorWindow_c : public Fl_Double_Window {

  puzzle_c * puzzle;
  std::function<void()> changed;
  std::string paletteFile;

  std::vector<piecePalette_t> palettes;
  Fl_Choice * choice;
  paletteStrip_c * strip;
  Fl_Button * swatch[3];
  unsigned int colorOne = 0xB8884A;
  unsigned int colorA = 0xB8884A;
  unsigned int colorB = 0x5E4030;

  void loadPalettes(const std::string & select);
  const piecePalette_t * selected(void) const;
  std::vector<unsigned int> pieceShapes(void) const;
  void paintShapes(const std::function<int(unsigned int, unsigned int)> & colorOf);
  void pickColor(unsigned int * c, Fl_Button * b);

public:

  pieceColorWindow_c(puzzle_c * p, std::function<void()> changedCb, const std::string & paletteFileName);

  /** the shapes that are not the result of any problem, in order */
  static std::vector<unsigned int> piecesOf(const puzzle_c * p);

  void cb_choice(void);
  void cb_apply(void);
  void cb_paintOne(void);
  void cb_paintTwo(void);
  void cb_reset(void);
  void cb_save(void);
  void cb_swatch(int which);
};

#endif
