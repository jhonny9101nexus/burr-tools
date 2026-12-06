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
#ifndef __THEME_H__
#define __THEME_H__

/* Light/dark theme of the FLTK interface.
 *
 * The theme is read from the configuration once, at startup, and stays fixed
 * until the program is restarted: FLTK widgets copy their colours when they
 * are built, so switching live would mean rebuilding every window.
 *
 * With the light theme every function here returns the value the caller
 * passes, or the one the code used before the theme existed, so the light
 * theme looks exactly as it always did.
 *
 * The dark theme draws flat boxes of its own instead of the "oxy" scheme's
 * gradients, in the palette approved for it: window, panels, controls,
 * borders, text, and an accent colour (selection, focus of text fields,
 * active and pressed buttons, selected tab, check marks, progress bars).
 * State colours are fixed: green means correct, orange means warnings and
 * errors.
 */

#include <FL/Enumerations.H>

class Fl_Window;
class Fl_Widget;

namespace theme {

  /* Accent choices, in the order of Sonex JB's modes. The index is what the
   * configuration stores.
   */
  enum accent_e { accentGreen, accentBlue, accentOrange, accentCount };

  /* Set the FLTK colour map and box drawing for the theme. Call after
   * Fl::scheme() and Fl::get_system_colors(), before any window is built.
   */
  void apply(bool dark, int accent);

  bool dark(void);

  /* Accent colour (dark theme); FL_SELECTION_COLOR with the light theme. */
  Fl_Color accent(void);

  /* Selection colour of toggle and group buttons whose normal colour is c. */
  Fl_Color toggleSelection(Fl_Color c);

  /* Colour a pressed push button fills with. */
  Fl_Color buttonSelection(Fl_Color light);

  /* Colour of the bar that marks the selected tab. */
  Fl_Color tabSelection(Fl_Color light);

  /* Text drawn on the accent: #0D1117 with the dark theme. */
  Fl_Color onAccent(Fl_Color light);

  /* Check mark of check boxes and dot of radio buttons. */
  Fl_Color checkMark(Fl_Color light);

  /* Box of check boxes: one with a border that stands out from the panel. */
  Fl_Boxtype checkBox(Fl_Boxtype light);

  /* Extra pixels on each side of an icon button, so that the accent shows
   * around the icon's light plate when the button is active.
   */
  int imagePad(void);

  /* Progress bars. */
  Fl_Color progress(void);

  /* Window background, list background and the 3D view's background. */
  Fl_Color window(Fl_Color light);
  Fl_Color list(Fl_Color light);
  Fl_Color view3D(Fl_Color light);

  /* State colours. */
  Fl_Color stateOk(void);
  Fl_Color stateWarning(void);

  /* Axis colours of the X, Y and Z labels and of the editor's axis bars.
   * The light theme keeps the colour the caller passes, because the labels
   * and the bars never used quite the same shades.
   */
  Fl_Color axisX(Fl_Color light);
  Fl_Color axisY(Fl_Color light);
  Fl_Color axisZ(Fl_Color light);

  /* Text and lines drawn straight onto a panel, the grey help text of the
   * settings dialog, and secondary labels such as group titles.
   */
  Fl_Color panelText(void);
  Fl_Color tableLine(void);
  Fl_Color hintText(void);
  Fl_Color secondaryText(Fl_Color light);

  /* Alternate rows of the shape information table. */
  Fl_Color stripe(void);

  /* Trough of the Z plane slider in the voxel editor. */
  Fl_Color sliderTrough(void);

  /* Accent border of a text field that has the keyboard focus. Call at the
   * end of the field's draw(). Does nothing with the light theme.
   */
  void drawFocus(const Fl_Widget * w);

  /* Frame of the selected block in a block list. Returns false with the
   * light theme, which keeps its own black and white frame.
   */
  bool drawSelectedBlock(int x, int y, int w, int h);

  /* While one of these exists the grey ramp is a light one, for widgets
   * that shade themselves from the ramp rather than from their colour
   * (Fl_Roller). Does nothing with the light theme.
   */
  class lightGreys {
      unsigned int saved[24];
    public:
      lightGreys(void);
      ~lightGreys(void);
      lightGreys(const lightGreys &) = delete;
      lightGreys & operator=(const lightGreys &) = delete;
  };

  /* «Moderno» background. Light theme: a vertical gradient from bottom to
   * top. Dark theme: a radial one from the centre to the edges.
   */
  void modernGradient(float bottom[3], float top[3]);
  void modernRadial(float centre[3], float edge[3]);

  /* Dark title bars on Windows 10/11. apply() arranges for every FLTK
   * window, message boxes included, to get one as soon as it is shown; this
   * does it for one window. Does nothing elsewhere or with the light theme.
   */
  void titleBar(Fl_Window * w);
}

#endif
