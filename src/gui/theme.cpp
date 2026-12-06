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
#include "theme.h"

#include <FL/Fl.H>
#include <FL/Fl_Tooltip.H>
#include <FL/Fl_Widget.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#ifdef _WIN32
#include <FL/platform.H>
#include <windows.h>
#include <set>
#endif

#include <math.h>

namespace {

  bool isDark = false;
  Fl_Color accentColour = FL_SELECTION_COLOR;

  /* The approved dark palette, as 0xRRGGBB. */
  const unsigned int cWindow  = 0x0D1117;  // window background
  const unsigned int cPanel   = 0x111821;  // panels and group frames
  const unsigned int cControl = 0x161D27;  // fields, lists, buttons at rest
  const unsigned int cBorder  = 0x232C38;  // borders and separators
  /* Check box borders and others that need more contrast. The palette has
   * #4A5768, which is 2.3:1 against a field; this is the same blue grey
   * raised to 4.5:1 against a field (4.8:1 against a panel).
   */
  const unsigned int cStrong  = 0x76869C;
  const unsigned int cText    = 0xE8EDF3;  // text
  const unsigned int cHint    = 0x8E9AA8;  // secondary text and labels
  const unsigned int cView    = 0x0F151D;  // 3D view, classic styles
  const unsigned int cViewMid = 0x1B2430;  // centre of the «Moderno» gradient

  /* Accent tones in accent_e order: verde, azul, naranja. */
  const unsigned int accents[theme::accentCount] = { 0x3DDC84, 0x4A9EFF, 0xF08A3C };

  Fl_Color hex(unsigned int v) { return (Fl_Color)(v << 8); }

  void hexTo3f(unsigned int v, float out[3]) {
    out[0] = ((v >> 16) & 0xFF) / 255.0f;
    out[1] = ((v >>  8) & 0xFF) / 255.0f;
    out[2] = ( v        & 0xFF) / 255.0f;
  }

  /* WCAG relative luminance and contrast ratio. */
  double luminance(Fl_Color c) {
    unsigned char rgb[3];
    Fl::get_color(c, rgb[0], rgb[1], rgb[2]);
    double l[3];
    for (int i = 0; i < 3; i++) {
      double v = rgb[i] / 255.0;
      l[i] = (v <= 0.03928) ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
    }
    return 0.2126 * l[0] + 0.7152 * l[1] + 0.0722 * l[2];
  }

  double contrast(Fl_Color a, Fl_Color b) {
    double la = luminance(a), lb = luminance(b);
    return (la > lb) ? (la + 0.05) / (lb + 0.05) : (lb + 0.05) / (la + 0.05);
  }

  /* FLTK asks this for a readable text colour on a given background (labels
   * of pressed buttons, selected menu entries, check marks...). Keep the
   * colour asked for when it reaches 4.5:1; otherwise use the palette's
   * dark (#0D1117) or light text, whichever reads better. On the accent that
   * is always the dark one.
   */
  Fl_Color readable(Fl_Color fg, Fl_Color bg, int, int) {
    if (contrast(fg, bg) >= 4.5)
      return fg;
    Fl_Color darkText = hex(cWindow), lightText = hex(cText);
    return (contrast(darkText, bg) >= contrast(lightText, bg)) ? darkText : lightText;
  }

  /* Box drawing of the dark theme: flat fills with a one pixel border. */

  void fillRect(int x, int y, int w, int h, Fl_Color c) {
    if (w <= 0 || h <= 0) return;
    fl_color(c);
    fl_rectf(x, y, w, h);
  }

  void borderRect(int x, int y, int w, int h, Fl_Color c) {
    if (w <= 0 || h <= 0) return;
    fl_color(c);
    fl_rect(x, y, w, h);
  }

  /* A filled box keeps a border in its own colour when it is the accent, so
   * that a pressed button is one solid block of accent.
   */
  Fl_Color borderFor(Fl_Color fill) {
    return (fill == accentColour) ? fill : hex(cBorder);
  }

  /* Buttons, tabs, menu bar, scrollbar knobs: a control at rest unless the
   * widget asked for a colour of its own.
   */
  void raisedBox(int x, int y, int w, int h, Fl_Color c) {
    Fl_Color f = (c == FL_BACKGROUND_COLOR) ? hex(cControl) : c;
    fillRect(x + 1, y + 1, w - 2, h - 2, f);
    borderRect(x, y, w, h, borderFor(f));
  }

  /* Text fields, lists, pressed buttons, group frames and separators: the
   * widget's own colour with a border.
   */
  void sunkenBox(int x, int y, int w, int h, Fl_Color c) {
    fillRect(x + 1, y + 1, w - 2, h - 2, c);
    borderRect(x, y, w, h, borderFor(c));
  }

  void frameOnly(int x, int y, int w, int h, Fl_Color) {
    borderRect(x, y, w, h, hex(cBorder));
  }

  void checkBox(int x, int y, int w, int h, Fl_Color c) {
    fillRect(x + 1, y + 1, w - 2, h - 2, c);
    borderRect(x, y, w, h, hex(cStrong));
  }

  void roundUp(int x, int y, int w, int h, Fl_Color c) {
    fl_color((c == FL_BACKGROUND_COLOR) ? hex(cControl) : c);
    fl_pie(x, y, w, h, 0, 360);
    fl_color(hex(cBorder));
    fl_arc(x, y, w, h, 0, 360);
  }

  void roundDown(int x, int y, int w, int h, Fl_Color c) {
    fl_color(c);
    fl_pie(x, y, w, h, 0, 360);
    fl_color(hex(cStrong));
    fl_arc(x, y, w, h, 0, 360);
  }

  void installBoxes(void) {

    Fl::set_boxtype(FL_UP_BOX,          raisedBox, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_UP_BOX,     raisedBox, 1, 1, 2, 2);
    Fl::set_boxtype(FL_EMBOSSED_BOX,    raisedBox, 1, 1, 2, 2);

    Fl::set_boxtype(FL_DOWN_BOX,        sunkenBox, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_DOWN_BOX,   sunkenBox, 1, 1, 2, 2);
    Fl::set_boxtype(FL_ENGRAVED_BOX,    sunkenBox, 1, 1, 2, 2);
    Fl::set_boxtype(FL_BORDER_BOX,      sunkenBox, 1, 1, 2, 2);

    Fl::set_boxtype(FL_UP_FRAME,        frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_DOWN_FRAME,      frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_UP_FRAME,   frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_DOWN_FRAME, frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_ENGRAVED_FRAME,  frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_EMBOSSED_FRAME,  frameOnly, 1, 1, 2, 2);
    Fl::set_boxtype(FL_BORDER_FRAME,    frameOnly, 1, 1, 2, 2);

    /* Radio buttons draw their circle with the round boxes. */
    Fl::set_boxtype(_FL_ROUND_UP_BOX,   roundUp,   2, 2, 4, 4);
    Fl::set_boxtype(_FL_ROUND_DOWN_BOX, roundDown, 2, 2, 4, 4);

    /* Check boxes: Fl_Light_Button only draws a check mark into a few box
     * types, and FL_DOWN_BOX is also every text field's. The plastic down
     * box is one of those few and nothing here uses it otherwise; FLTK never
     * replaces a box type that has been set.
     */
    Fl::set_boxtype(_FL_PLASTIC_DOWN_BOX, checkBox, 1, 1, 2, 2);
  }

#ifdef _WIN32
  /* Runs on every pass of the event loop: give each newly shown top-level
   * window a dark title bar. The set holds only the windows that exist now,
   * so a handle Windows hands out again is treated as new.
   */
  void darkenNewWindows(void *) {

    static std::set<HWND> done;
    std::set<HWND> now;

    for (Fl_Window * w = Fl::first_window(); w; w = Fl::next_window(w)) {
      HWND h = fl_xid(w);
      if (!h)
        continue;
      if (!done.count(h))
        theme::titleBar(w);
      now.insert(h);
    }

    done.swap(now);
  }
#endif
}

void theme::apply(bool dark, int accent) {

  isDark = dark;

  if (!dark)
    return;

  if (accent < 0 || accent >= accentCount)
    accent = accentGreen;

  /* FL_BACKGROUND_COLOR is the panel colour: most of the interface is
   * panels. Windows get cWindow explicitly (see window()).
   */
  Fl::background((cPanel >> 16) & 0xFF, (cPanel >> 8) & 0xFF, cPanel & 0xFF);
  Fl::background2((cControl >> 16) & 0xFF, (cControl >> 8) & 0xFF, cControl & 0xFF);
  Fl::foreground((cText >> 16) & 0xFF, (cText >> 8) & 0xFF, cText & 0xFF);

  accentColour = hex(accents[accent]);

  /* Selection in menus, lists and text fields. */
  Fl::set_color(FL_SELECTION_COLOR, accentColour);

  fl_contrast_function(readable);
  fl_contrast_mode(FL_CONTRAST_CUSTOM);

  installBoxes();

  Fl_Tooltip::color(hex(cControl));
  Fl_Tooltip::textcolor(hex(cText));

#ifdef _WIN32
  Fl::add_check(darkenNewWindows);
#endif
}

bool theme::dark(void) { return isDark; }

Fl_Color theme::accent(void) { return isDark ? accentColour : FL_SELECTION_COLOR; }

Fl_Color theme::toggleSelection(Fl_Color c) { return isDark ? accentColour : fl_lighter(c); }

Fl_Color theme::buttonSelection(Fl_Color light) { return isDark ? accentColour : light; }

Fl_Color theme::tabSelection(Fl_Color light) { return isDark ? accentColour : light; }

Fl_Color theme::onAccent(Fl_Color light) { return isDark ? hex(cWindow) : light; }

Fl_Color theme::checkMark(Fl_Color light) { return isDark ? accentColour : light; }

Fl_Boxtype theme::checkBox(Fl_Boxtype light) { return isDark ? _FL_PLASTIC_DOWN_BOX : light; }

int theme::imagePad(void) { return isDark ? 2 : 0; }

Fl_Color theme::progress(void) { return isDark ? accentColour : (Fl_Color)4; }

Fl_Color theme::window(Fl_Color light) { return isDark ? hex(cWindow) : light; }

Fl_Color theme::list(Fl_Color light) { return isDark ? hex(cControl) : light; }

Fl_Color theme::view3D(Fl_Color light) { return isDark ? hex(cView) : light; }

Fl_Color theme::stateOk(void) { return isDark ? fl_rgb_color(0x34, 0xC7, 0x7B) : fl_rgb_color(0, 192, 0); }

Fl_Color theme::stateWarning(void) { return isDark ? fl_rgb_color(0xFF, 0x9F, 0x43) : fl_rgb_color(255, 0, 0); }

Fl_Color theme::axisX(Fl_Color light) { return isDark ? fl_rgb_color(0xFF, 0x6B, 0x6B) : light; }
Fl_Color theme::axisY(Fl_Color light) { return isDark ? fl_rgb_color(0x4C, 0xD0, 0x7D) : light; }
Fl_Color theme::axisZ(Fl_Color light) { return isDark ? fl_rgb_color(0x6A, 0xAE, 0xFF) : light; }

Fl_Color theme::panelText(void) { return isDark ? hex(cText) : FL_BLACK; }

Fl_Color theme::tableLine(void) { return isDark ? hex(cBorder) : FL_BLACK; }

Fl_Color theme::hintText(void) { return isDark ? hex(cHint) : FL_INACTIVE_COLOR; }

Fl_Color theme::secondaryText(Fl_Color light) { return isDark ? hex(cHint) : light; }

Fl_Color theme::stripe(void) { return isDark ? hex(cControl) : fl_rgb_color(150, 150, 150); }

Fl_Color theme::sliderTrough(void) { return isDark ? hex(cControl) : (Fl_Color)237; }

void theme::drawFocus(const Fl_Widget * w) {
  if (!isDark || Fl::focus() != w)
    return;
  borderRect(w->x(), w->y(), w->w(), w->h(), accentColour);
}

bool theme::drawSelectedBlock(int x, int y, int w, int h) {
  if (!isDark)
    return false;
  borderRect(x, y, w, h, accentColour);
  borderRect(x + 1, y + 1, w - 2, h - 2, accentColour);
  borderRect(x + 2, y + 2, w - 4, h - 4, hex(cWindow));
  return true;
}

theme::lightGreys::lightGreys(void) {
  if (!isDark)
    return;
  for (int i = 0; i < 24; i++)
    saved[i] = Fl::get_color((Fl_Color)(FL_GRAY_RAMP + i));
  Fl::background((cHint >> 16) & 0xFF, (cHint >> 8) & 0xFF, cHint & 0xFF);
}

theme::lightGreys::~lightGreys(void) {
  if (!isDark)
    return;
  for (int i = 0; i < 24; i++)
    Fl::set_color((Fl_Color)(FL_GRAY_RAMP + i), saved[i]);
}

void theme::modernGradient(float bottom[3], float top[3]) {

  static const float lightBottom[3] = { 0.82f, 0.86f, 0.91f };
  static const float lightTop[3]    = { 0.98f, 0.985f, 0.99f };

  for (int i = 0; i < 3; i++) {
    bottom[i] = lightBottom[i];
    top[i]    = lightTop[i];
  }
}

void theme::modernRadial(float centre[3], float edge[3]) {
  hexTo3f(cViewMid, centre);
  hexTo3f(cView, edge);
}

void theme::titleBar(Fl_Window * w) {

#ifdef _WIN32
  if (!isDark || !w || !w->shown())
    return;

  /* DwmSetWindowAttribute is looked up at run time so that the program
   * neither links dwmapi nor fails to start where it is missing.
   */
  typedef HRESULT (WINAPI *setAttr_t)(HWND, DWORD, LPCVOID, DWORD);
  static setAttr_t setAttr = nullptr;
  static bool looked = false;

  if (!looked) {
    looked = true;
    if (HMODULE dwm = LoadLibraryA("dwmapi.dll"))
      setAttr = (setAttr_t)(void(*)(void))GetProcAddress(dwm, "DwmSetWindowAttribute");
  }

  if (!setAttr)
    return;

  HWND hwnd = fl_xid(w);
  if (!hwnd)
    return;

  /* DWMWA_USE_IMMERSIVE_DARK_MODE is 20 from Windows 10 20H1 on; builds
   * before that used 19.
   */
  BOOL on = TRUE;
  if (FAILED(setAttr(hwnd, 20, &on, sizeof(on))))
    setAttr(hwnd, 19, &on, sizeof(on));
#else
  (void)w;
#endif
}
