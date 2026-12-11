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
#include "piececolorpicker.h"

#include "WindowWidgets.h"
#include "theme.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Tooltip.H>
#include <FL/fl_draw.H>
#pragma GCC diagnostic pop

#include <algorithm>
#include <math.h>
#include <stdio.h>

/* a grid of colour cells, with an optional name under each of them */
class swatchGrid_c : public Fl_Widget {

public:

  typedef void (*pick_f)(unsigned int colour, void * data);

private:

  std::vector<unsigned int> colours;
  std::vector<std::string> names;
  int columns;
  int cellW, cellH;
  int labelH;
  int marked = -1;        ///< colour with the frame of the current colour, -1 none
  int hover = -1;
  pick_f action;
  void * actionData;
  std::string tips[2];
  int tipBuf = 0;

  int cellAt(int px, int py) const {
    int cx = (px - x()) / (cellW + 4);
    int cy = (py - y()) / (cellH + labelH + 4);
    if (px < x() || py < y() || cx >= columns) return -1;
    int i = cy * columns + cx;
    return (i >= 0 && (size_t)i < colours.size()) ? i : -1;
  }

  std::string tip(int i) const {
    char hex[8];
    snprintf(hex, sizeof(hex), "#%06X", colours[(size_t)i]);
    if ((size_t)i < names.size() && !names[(size_t)i].empty())
      return names[(size_t)i] + "  " + hex;
    return hex;
  }

public:

  swatchGrid_c(int x, int y, int w, int h, int cols, int cw, int ch, int lh, pick_f f, void * d) :
    Fl_Widget(x, y, w, h), columns(cols), cellW(cw), cellH(ch), labelH(lh), action(f), actionData(d) {}

  void set(const std::vector<unsigned int> & c, const std::vector<std::string> & n) {
    colours = c;
    names = n;
    hover = -1;
    redraw();
  }

  void mark(int colour) { marked = colour; redraw(); }

  void draw(void) override {

    fl_color(color());
    fl_rectf(x(), y(), w(), h());
    fl_font(labelfont(), 10);

    for (size_t i = 0; i < colours.size(); i++) {
      const int cx = x() + (int)(i % (size_t)columns) * (cellW + 4);
      const int cy = y() + (int)(i / (size_t)columns) * (cellH + labelH + 4);
      const unsigned int c = colours[i];

      fl_rectf(cx, cy, cellW, cellH, (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);

      /* a plain border, so that dark colours show on the dark panel too */
      fl_color(theme::hintText());
      fl_rect(cx, cy, cellW, cellH);

      if ((int)i == hover) {
        fl_color(FL_FOREGROUND_COLOR);
        fl_rect(cx - 1, cy - 1, cellW + 2, cellH + 2);
      }

      if (marked >= 0 && (unsigned int)marked == c) {
        fl_color(theme::accent());
        fl_rect(cx - 2, cy - 2, cellW + 4, cellH + 4);
        fl_rect(cx - 1, cy - 1, cellW + 2, cellH + 2);
      }

      if (labelH > 0 && i < names.size() && !names[i].empty()) {
        fl_color(theme::secondaryText(FL_FOREGROUND_COLOR));
        fl_draw(names[i].c_str(), cx - 2, cy + cellH + 1, cellW + 4, labelH, FL_ALIGN_CENTER | FL_ALIGN_CLIP);
      }
    }
  }

  int handle(int event) override {
    switch (event) {
    case FL_ENTER:
    case FL_MOVE: {
      int i = cellAt(Fl::event_x(), Fl::event_y());
      if (i != hover) {
        hover = i;
        redraw();
      }
      if (i >= 0) {
        tipBuf = 1 - tipBuf;
        tips[tipBuf] = tip(i);
        const int cx = x() + (i % columns) * (cellW + 4);
        const int cy = y() + (i / columns) * (cellH + labelH + 4);
        Fl_Tooltip::enter_area(this, cx, cy, cellW, cellH, tips[tipBuf].c_str());
      } else {
        Fl_Tooltip::enter_area(this, x(), y(), w(), h(), nullptr);
      }
      return 1;
    }
    case FL_LEAVE:
      hover = -1;
      redraw();
      return 1;
    case FL_PUSH:
      return cellAt(Fl::event_x(), Fl::event_y()) >= 0 ? 1 : 0;
    case FL_RELEASE: {
      int i = cellAt(Fl::event_x(), Fl::event_y());
      if (i >= 0 && action)
        action(colours[(size_t)i], actionData);
      return 1;
    }
    }
    return Fl_Widget::handle(event);
  }
};

namespace {

  const int WIN_W = 372;
  const int PAD = 12;
  const int BTN_H = 24;

  unsigned int rgb(double r, double g, double b) {
    auto c = [](double v) { return (unsigned int)(v < 0 ? 0 : (v > 1 ? 255 : floor(v * 255 + 0.5))); };
    return (c(r) << 16) | (c(g) << 8) | c(b);
  }

  unsigned int hsl(double h, double s, double l) {
    const double c = (1 - fabs(2 * l - 1)) * s;
    const double hp = h / 60.0;
    const double x = c * (1 - fabs(fmod(hp, 2.0) - 1));
    double r = 0, g = 0, b = 0;
    if (hp < 1) { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else { r = c; b = x; }
    const double m = l - c / 2;
    return rgb(r + m, g + m, b + m);
  }
}

std::vector<unsigned int> pieceColorPicker_c::standardColours(void) {
  static const double hues[8] = { 0, 28, 52, 120, 175, 215, 270, 320 };
  static const double lights[5] = { 0.80, 0.65, 0.50, 0.36, 0.24 };

  std::vector<unsigned int> r;
  for (double l : lights)
    for (double h : hues)
      r.push_back(hsl(h, 0.85, l));
  for (int i = 0; i < 8; i++)
    r.push_back(rgb(i / 7.0, i / 7.0, i / 7.0));
  return r;
}

static void pick_stub(unsigned int colour, void * v) { ((pieceColorPicker_c *)v)->choose((int)colour); }
static void cb_choice_stub(Fl_Widget *, void * v) { ((pieceColorPicker_c *)v)->cb_choice(); }
static void cb_more_stub(Fl_Widget *, void * v) { ((pieceColorPicker_c *)v)->cb_more(); }
static void cb_auto_stub(Fl_Widget *, void * v) { ((pieceColorPicker_c *)v)->cb_automatic(); }
static void cb_cancel_stub(Fl_Widget *, void * v) { ((pieceColorPicker_c *)v)->cb_cancel(); }

pieceColorPicker_c::pieceColorPicker_c(const char * title, int currentColour, bool withAutomatic,
                                       const std::string & paletteFileName, const std::string & recentFileName) :
  Fl_Double_Window(WIN_W, 100), paletteFile(paletteFileName), recentFile(recentFileName),
  allowAutomatic(withAutomatic), current(currentColour), result(currentColour) {

  copy_label(title);
  palettes = piecepalette::load(paletteFile);

  int y = PAD;

  /* the current colour */
  currentSwatch = new swatchGrid_c(PAD, y, 60, 44, 1, 56, 40, 0, nullptr, nullptr);
  hexBox = new Fl_Box(PAD + 72, y, WIN_W - 2 * PAD - 72, 22);
  hexBox->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  hexBox->labelfont(FL_HELVETICA_BOLD);
  nameBox = new Fl_Box(PAD + 72, y + 22, WIN_W - 2 * PAD - 72, 22);
  nameBox->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  nameBox->labelcolor(theme::secondaryText(FL_FOREGROUND_COLOR));
  y += 44 + 14;

  /* palette */
  Fl_Box * lbl = new Fl_Box(PAD, y, 60, BTN_H, "Paleta");
  lbl->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  choice = new Fl_Choice(PAD + 62, y, 200, BTN_H);
  for (auto & p : palettes) {
    std::string n = p.name;
    for (auto & ch : n) if (ch == '/') ch = '-';
    choice->add(n.c_str());
  }
  choice->value(0);
  choice->callback(cb_choice_stub, this);
  y += BTN_H + 6;

  /* up to 3 rows of 6, with room for the name of each colour */
  paletteGrid = new swatchGrid_c(PAD, y, WIN_W - 2 * PAD, 3 * 42, 6, 52, 26, 12, pick_stub, this);
  y += 3 * 42 + 8;

  lbl = new Fl_Box(PAD, y, 200, 18, "Est\xC3\xA1ndar");
  lbl->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  y += 20;
  standardGrid = new swatchGrid_c(PAD, y, WIN_W - 2 * PAD, 6 * 26, 8, 38, 22, 0, pick_stub, this);
  standardGrid->set(standardColours(), {});
  y += 6 * 26 + 6;

  lbl = new Fl_Box(PAD, y, 200, 18, "Recientes");
  lbl->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  y += 20;
  recentGrid = new swatchGrid_c(PAD, y, WIN_W - 2 * PAD, 26, 10, 28, 22, 0, pick_stub, this);
  const std::vector<unsigned int> recent = piecepalette::loadRecent(recentFile);
  recentGrid->set(recent, {});
  recentNote = new Fl_Box(PAD, y, WIN_W - 2 * PAD, 22, "Ninguno todav\xC3\xAD" "a");
  recentNote->labelcolor(theme::secondaryText(FL_FOREGROUND_COLOR));
  recentNote->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  if (!recent.empty()) recentNote->hide();
  y += 26 + 8;

  new FlatButton(PAD, y, 130, BTN_H, "M\xC3\xA1s colores...", "Abrir el selector completo", cb_more_stub, this);
  new FlatButton(WIN_W - PAD - 90, y, 90, BTN_H, "Cancelar", "Cerrar sin cambiar el color", cb_cancel_stub, this);
  y += BTN_H + 14;

  if (allowAutomatic) {
    /* apart from the swatches, behind a line, so it is not hit by mistake */
    Fl_Box * line = new Fl_Box(PAD, y, WIN_W - 2 * PAD, 1);
    line->box(FL_FLAT_BOX);
    line->color(theme::tableLine());
    y += 14;
    new FlatButton(PAD, y, 170, BTN_H, "Autom\xC3\xA1tico", "Quitar el color propio: la pieza vuelve a su color autom\xC3\xA1tico", cb_auto_stub, this);
    Fl_Box * note = new Fl_Box(PAD + 178, y, WIN_W - 2 * PAD - 178, BTN_H, "Quita el color propio");
    note->labelcolor(theme::secondaryText(FL_FOREGROUND_COLOR));
    note->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y += BTN_H + PAD;
  } else {
    y += 4;
  }

  size(WIN_W, y);
  end();

  fullHeight = y;
  bool after = false;
  for (int i = 0; i < children(); i++) {
    Fl_Widget * c = child(i);
    if (after) below.push_back({ c, c->y() });
    if (c == paletteGrid) after = true;
  }

  const int shown = (current >= 0) ? current : -1;
  currentSwatch->set(shown >= 0 ? std::vector<unsigned int>{ (unsigned int)shown } : std::vector<unsigned int>{}, {});

  std::string hex = "Autom\xC3\xA1tico";
  if (current >= 0) {
    char h[8];
    snprintf(h, sizeof(h), "#%06X", (unsigned int)current);
    hex = h;
  }
  hexBox->copy_label(hex.c_str());
  nameBox->copy_label(current >= 0 ? nameOf((unsigned int)current).c_str() : "La pieza usa su color autom\xC3\xA1tico");

  showPalette();
  set_modal();
}

std::string pieceColorPicker_c::nameOf(unsigned int colour) const {
  for (auto & p : palettes)
    for (size_t i = 0; i < p.colors.size(); i++)
      if (p.colors[i] == colour && i < p.names.size() && !p.names[i].empty())
        return p.names[i];
  return "";
}

void pieceColorPicker_c::showPalette(void) {
  int v = choice->value();
  if (v < 0 || (size_t)v >= palettes.size()) return;
  const piecePalette_t & p = palettes[(size_t)v];

  std::vector<unsigned int> cols(p.colors.begin(), p.colors.begin() + (long)std::min<size_t>(p.colors.size(), 18));
  std::vector<std::string> names(p.names.begin(), p.names.begin() + (long)std::min(p.names.size(), cols.size()));
  paletteGrid->set(cols, names);

  /* only as many rows as the palette has */
  const int rows = std::max<int>(1, (int)((cols.size() + 5) / 6));
  const int delta = (rows - 3) * 42;
  paletteGrid->size(paletteGrid->w(), rows * 42);
  for (auto & b : below)
    b.first->position(b.first->x(), b.second + delta);
  size(WIN_W, fullHeight + delta);
  redraw();

  paletteGrid->mark(current);
  standardGrid->mark(current);
  recentGrid->mark(current);
}

void pieceColorPicker_c::cb_choice(void) { showPalette(); }

void pieceColorPicker_c::choose(int colour) {
  result = colour;
  chosen = true;
  if (colour >= 0)
    piecepalette::pushRecent(recentFile, (unsigned int)colour);
  hide();
}

void pieceColorPicker_c::cb_more(void) {
  const unsigned int cur = (current >= 0) ? (unsigned int)current : 0x808080;
  uchar r = (uchar)((cur >> 16) & 0xFF), g = (uchar)((cur >> 8) & 0xFF), b = (uchar)(cur & 0xFF);
  if (fl_color_chooser("Color", r, g, b))
    choose(((int)r << 16) | ((int)g << 8) | b);
}

void pieceColorPicker_c::cb_automatic(void) { choose(-1); }

void pieceColorPicker_c::cb_cancel(void) { chosen = false; hide(); }

bool pieceColorPicker_c::pick(const char * title, int * colour, bool withAutomatic,
                              const std::string & paletteFileName, const std::string & recentFileName) {
  pieceColorPicker_c w(title, *colour, withAutomatic, paletteFileName, recentFileName);
  w.show();
  while (w.visible())
    Fl::wait();

  if (!w.chosen) return false;
  *colour = w.result;
  return true;
}
