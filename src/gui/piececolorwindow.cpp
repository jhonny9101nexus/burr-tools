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
#include "piececolorwindow.h"

#include "piececolor.h"
#include "piececolorpicker.h"
#include "configuration.h"
#include "WindowWidgets.h"
#include "theme.h"

#include "../lib/puzzle.h"
#include "../lib/problem.h"
#include "../lib/voxel.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>
#pragma GCC diagnostic pop

#include <set>

/* a strip that shows the colours of the selected palette */
class paletteStrip_c : public Fl_Widget {

  std::vector<unsigned int> cols;

public:

  paletteStrip_c(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}

  void setColors(const std::vector<unsigned int> & c) { cols = c; redraw(); }

  void draw(void) override {
    fl_color(theme::tableLine());
    fl_rectf(x(), y(), w(), h());

    if (cols.empty()) return;

    const int inner = w() - 2;
    for (size_t i = 0; i < cols.size(); i++) {
      int x0 = x() + 1 + (int)(i * inner / cols.size());
      int x1 = x() + 1 + (int)((i + 1) * inner / cols.size());
      fl_rectf(x0, y() + 1, x1 - x0, h() - 2,
               (cols[i] >> 16) & 0xFF, (cols[i] >> 8) & 0xFF, cols[i] & 0xFF);
    }
  }
};

namespace {
  const int WIN_W = 470;
  const int WIN_H = 262;
  const int GAP = 8;
  const int BTN_H = 24;
}

static void cb_choice_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_choice(); }
static void cb_apply_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_apply(); }
static void cb_paintOne_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_paintOne(); }
static void cb_paintTwo_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_paintTwo(); }
static void cb_reset_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_reset(); }
static void cb_save_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_save(); }
static void cb_close_stub(Fl_Widget *, void * v) { ((Fl_Window *)v)->hide(); }
static void cb_swatch0_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_swatch(0); }
static void cb_swatch1_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_swatch(1); }
static void cb_swatch2_stub(Fl_Widget *, void * v) { ((pieceColorWindow_c *)v)->cb_swatch(2); }

static void setSwatch(Fl_Button * b, unsigned int c) {
  b->color(fl_rgb_color((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF));
  b->redraw();
}

pieceColorWindow_c::pieceColorWindow_c(puzzle_c * p, std::function<void()> changedCb, const std::string & paletteFileName) :
  Fl_Double_Window(WIN_W, WIN_H), puzzle(p), changed(std::move(changedCb)), paletteFile(paletteFileName) {

  label("Colores de las piezas");

  int y = GAP;

  /* palette */
  new Fl_Box(GAP, y, 60, BTN_H, "Paleta");
  choice = new Fl_Choice(GAP + 62, y, 190, BTN_H);
  choice->callback(cb_choice_stub, this);
  choice->tooltip("Paleta de colores");
  new FlatButton(GAP + 62 + 190 + GAP, y, WIN_W - (GAP + 62 + 190 + GAP) - GAP, BTN_H,
                 "Aplicar paleta", "Dar a las piezas los colores de la paleta, en orden", cb_apply_stub, this);
  y += BTN_H + GAP;

  strip = new paletteStrip_c(GAP, y, WIN_W - 2 * GAP, 22);
  y += 22 + GAP + 6;

  /* one colour */
  new Fl_Box(GAP, y, 100, BTN_H, "Un color");
  swatch[0] = new FlatButton(GAP + 104, y, 44, BTN_H, "", "Elegir el color", cb_swatch0_stub, this);
  new FlatButton(GAP + 104 + 44 + GAP, y, 160, BTN_H, "Pintar todo",
                 "Pintar todas las piezas de este color", cb_paintOne_stub, this);
  y += BTN_H + GAP;

  /* two alternating colours */
  new Fl_Box(GAP, y, 100, BTN_H, "Dos alternos");
  swatch[1] = new FlatButton(GAP + 104, y, 44, BTN_H, "", "Elegir el primer color", cb_swatch1_stub, this);
  swatch[2] = new FlatButton(GAP + 104 + 44 + 4, y, 44, BTN_H, "", "Elegir el segundo color", cb_swatch2_stub, this);
  new FlatButton(GAP + 104 + 44 + 4 + 44 + GAP, y, 160, BTN_H, "Pintar alternos",
                 "Pintar las piezas alternando los dos colores", cb_paintTwo_stub, this);
  y += BTN_H + GAP + 6;

  /* the rest */
  new FlatButton(GAP, y, 215, BTN_H, "Colores autom\xC3\xA1ticos",
                 "Quitar los colores propios de todas las piezas", cb_reset_stub, this);
  new FlatButton(GAP + 215 + GAP, y, WIN_W - (GAP + 215 + GAP) - GAP, BTN_H, "Guardar como paleta...",
                 "Guardar los colores que tienen ahora las piezas como una paleta nueva", cb_save_stub, this);
  y += BTN_H + GAP;

  Fl_Box * note = new Fl_Box(GAP, y, WIN_W - 2 * GAP, 36, "La forma resultado de cada problema no se toca.");
  note->labelcolor(theme::secondaryText(FL_FOREGROUND_COLOR));
  note->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

  new FlatButton(WIN_W - GAP - 90, WIN_H - GAP - BTN_H, 90, BTN_H, "Cerrar", "Cerrar esta ventana", cb_close_stub, this);

  for (int i = 0; i < 3; i++) {
    swatch[i]->box(FL_UP_BOX);
    setSwatch(swatch[i], i == 0 ? colorOne : (i == 1 ? colorA : colorB));
  }

  end();
  loadPalettes("");
  set_modal();
}

std::vector<unsigned int> pieceColorWindow_c::piecesOf(const puzzle_c * p) {
  std::set<unsigned int> results;
  for (unsigned int i = 0; i < p->getNumberOfProblems(); i++)
    if (p->getProblem(i)->resultValid())
      results.insert(p->getProblem(i)->getResultId());

  std::vector<unsigned int> r;
  for (unsigned int s = 0; s < p->getNumberOfShapes(); s++)
    if (!results.count(s))
      r.push_back(s);
  return r;
}

std::vector<unsigned int> pieceColorWindow_c::pieceShapes(void) const { return piecesOf(puzzle); }

void pieceColorWindow_c::loadPalettes(const std::string & select) {
  palettes = piecepalette::load(paletteFile);

  choice->clear();
  int sel = 0;
  for (size_t i = 0; i < palettes.size(); i++) {
    /* '/' would be a submenu separator in FLTK's menus */
    std::string n = palettes[i].name;
    for (auto & ch : n) if (ch == '/') ch = '-';
    choice->add(n.c_str());
    if (palettes[i].name == select) sel = (int)i;
  }
  choice->value(sel);
  cb_choice();
}

const piecePalette_t * pieceColorWindow_c::selected(void) const {
  int v = choice->value();
  if (v < 0 || (size_t)v >= palettes.size()) return nullptr;
  return &palettes[(size_t)v];
}

void pieceColorWindow_c::cb_choice(void) {
  const piecePalette_t * p = selected();
  strip->setColors(p ? p->colors : std::vector<unsigned int>());
}

void pieceColorWindow_c::paintShapes(const std::function<int(unsigned int, unsigned int)> & colorOf) {
  std::vector<unsigned int> shapes = pieceShapes();
  for (unsigned int i = 0; i < shapes.size(); i++)
    puzzle->getShape(shapes[i])->setViewColor(colorOf(i, shapes[i]));
  changed();
}

void pieceColorWindow_c::cb_apply(void) {
  const piecePalette_t * p = selected();
  if (!p) return;
  const piecePalette_t pal = *p;
  paintShapes([&](unsigned int i, unsigned int) { return (int)piecepalette::cycled(pal, i); });
}

void pieceColorWindow_c::cb_paintOne(void) {
  const unsigned int c = colorOne;
  paintShapes([&](unsigned int, unsigned int) { return (int)c; });
}

void pieceColorWindow_c::cb_paintTwo(void) {
  const unsigned int a = colorA, b = colorB;
  paintShapes([&](unsigned int i, unsigned int) { return (int)((i % 2 == 0) ? a : b); });
}

void pieceColorWindow_c::cb_reset(void) {
  paintShapes([](unsigned int, unsigned int) { return -1; });
}

void pieceColorWindow_c::cb_save(void) {
  const char * in = fl_input("Nombre de la paleta", "");
  if (!in) return;

  piecePalette_t p;
  p.name = piecepalette::cleanName(in);
  if (p.name.empty()) return;
  if (piecepalette::isBuiltinName(p.name)) {
    fl_message("Ese nombre es de una paleta incluida. Elige otro.");
    return;
  }

  for (unsigned int s : pieceShapes())
    p.colors.push_back((pieceColorRi((int)s) << 16) | (pieceColorGi((int)s) << 8) | pieceColorBi((int)s));

  if (p.colors.empty() || !piecepalette::save(paletteFile, p)) {
    fl_message("No se pudo guardar la paleta.");
    return;
  }
  loadPalettes(p.name);
}

void pieceColorWindow_c::pickColor(unsigned int * c, Fl_Button * b) {
  int colour = (int)*c;
  if (pieceColorPicker_c::pick("Color", &colour, false, paletteFile, recentColorsFileName())) {
    *c = (unsigned int)colour;
    setSwatch(b, *c);
  }
}

void pieceColorWindow_c::cb_swatch(int which) {
  if (which == 0) pickColor(&colorOne, swatch[0]);
  else if (which == 1) pickColor(&colorA, swatch[1]);
  else pickColor(&colorB, swatch[2]);
}
