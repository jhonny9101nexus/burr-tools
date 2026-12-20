/* BurrTools -- see kanelpanel.h */
#include "kanelpanel.h"
#include "LFl_Tile.h"

#include "blocklistgroup.h"
#include "piececolor.h"
#include "separator.h"

#include "../lib/assembly.h"
#include "../lib/problem.h"
#include "../lib/voxel.h"

#include <algorithm>
#include <cstdio>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define GL_SILENCE_DEPRECATION 1
#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Window.H>
#include "theme.h"
#pragma GCC diagnostic pop

namespace {

const char * const ELLIPSIS = "\xE2\x80\xA6";
const char * const TIMES = "\xC3\x97";   /* the multiplication sign */

const int ROW_PAD = 6;     /* left and right margin of a row */
const int COL_GAP = 12;    /* gap between two columns */

/* drop the last UTF-8 character of t */
void dropLastChar(std::string & t) {
  size_t n = t.size();
  if (!n) return;
  n--;
  while (n > 0 && ((unsigned char)t[n] & 0xC0) == 0x80) n--;
  t.resize(n);
}

}

void KanelTable::setRows(const std::vector<row_t> & r) {
  rows = r;
  redraw();
}

int KanelTable::rowHeight(void) {
  fl_font(labelfont(), labelsize());
  return fl_height() + 4;   /* as high as a block */
}

/* the number columns are right aligned, so for them the right edge is returned */
void KanelTable::columns(int x, int w, int * nameX, int * nameR, int * kanelR, int * countR) {
  fl_font(labelfont(), labelsize());

  const int numW = (int)std::max(fl_width("K\xC3\xA4nel"), fl_width("8888"));
  const int cntW = (int)std::max(fl_width("Cant."), fl_width("\xC3\x97 88"));

  *countR = x + w - ROW_PAD;
  *kanelR = *countR - cntW - COL_GAP;
  *nameR = *kanelR - numW - COL_GAP;
  *nameX = x + ROW_PAD + rowHeight() - 8 + 6;   /* after the colour square */
}

int KanelTable::wantedHeight(unsigned int rowCount) {
  return rowHeight() * (1 + (int)std::min(rowCount, 6u)) + 4;
}

int KanelTable::headerHeight(void) {
  return rows.empty() ? 0 : rowHeight();
}

void KanelTable::drawHeader(int x, int y, int w, int h) {
  int nameX, nameR, kanelR, countR;
  columns(x, w, &nameX, &nameR, &kanelR, &countR);

  fl_font(labelfont(), labelsize());
  Fl_Color c = theme::secondaryText(FL_FOREGROUND_COLOR);
  fl_color(active() ? c : fl_inactive(c));

  const int base = y + h - 3 - fl_descent();
  fl_draw("Forma", nameX, base);
  fl_draw("K\xC3\xA4nel", kanelR - (int)fl_width("K\xC3\xA4nel"), base);
  fl_draw("Cant.", countR - (int)fl_width("Cant."), base);

  fl_color(theme::tableLine());
  fl_xyline(x, y + h - 1, x + w - 1);
}

void KanelTable::blockSize(unsigned int /*block*/, unsigned int *w, unsigned int *h) {
  /* a row takes the whole width, so every shape starts a new line */
  *w = this->w() > 0 ? this->w() : 1;
  *h = rowHeight();
}

void KanelTable::blockDraw(unsigned int block, int x, int y) {
  if (block >= rows.size()) return;
  const row_t & row = rows[block];

  const int w = this->w();
  const int h = rowHeight();

  int nameX, nameR, kanelR, countR;
  columns(x, w, &nameX, &nameR, &kanelR, &countR);

  /* colour square, grey when deactivated as the blocks */
  unsigned char r = (unsigned char)pieceColorRi(row.shape);
  unsigned char g = (unsigned char)pieceColorGi(row.shape);
  unsigned char b = (unsigned char)pieceColorBi(row.shape);
  if (!active()) {
    int gray = (3*r + 6*g + b) / 10;
    r = g = b = (unsigned char)gray;
  }
  const int sq = h - 8;
  fl_rectf(x + ROW_PAD, y + 4, sq, sq, r, g, b);
  fl_color(theme::tableLine());
  fl_rect(x + ROW_PAD, y + 4, sq, sq);

  fl_font(labelfont(), labelsize());
  const int base = y + h - 3 - fl_descent();
  fl_color(active() ? FL_FOREGROUND_COLOR : fl_inactive(FL_FOREGROUND_COLOR));

  /* the name, cut with an ellipsis when the window is narrow */
  std::string shown = row.name;
  const int maxw = nameR - nameX;
  if (fl_width(shown.c_str()) > maxw) {
    while (!shown.empty() && fl_width((shown + ELLIPSIS).c_str()) > maxw)
      dropLastChar(shown);
    shown += ELLIPSIS;
  }
  fl_draw(shown.c_str(), nameX, base);

  auto right = [&](const char * s, int edge) { fl_draw(s, edge - (int)fl_width(s), base); };

  char num[32];
  snprintf(num, sizeof(num), "%i", row.kanel);
  right(num, kanelR);
  snprintf(num, sizeof(num), "%s%u", TIMES, row.count);
  right(num, countR);
}

KanelPanel::KanelPanel(int x, int y, int w, int h) : layouter_c(x, y, w, h) {

  /* the title line also holds the checkbox, at its right end, so the table keeps
   * every row of the space */
  layouter_c * title = new layouter_c(0, 0, 1, 1);
  title->weight(1, 0);

  LSeparator_c * sep = new LSeparator_c(0, 0, 1, 1, "K\xC3\xA4nel", false);
  sep->weight(1, 0);

  check = new LFl_Check_Button("Mostrar K\xC3\xA4nel", 1, 0, 1, 1);
  check->tooltip("Escribir el n\xC3\xBAmero K\xC3\xA4nel en un extremo de cada barra de la vista 3D");

  title->end();

  table = new KanelTable(0, 0, 100, 100);
  LBlockListGroup_c * group = new LBlockListGroup_c(0, 1, 1, 1, table);
  group->tooltip("N\xC3\xBAmero K\xC3\xA4nel de las formas de la soluci\xC3\xB3n que se est\xC3\xA1 viendo, con cu\xC3\xA1ntas piezas de cada una");
  group->weight(1, 1);

  end();

  /* nothing to show until a solution is shown */
  isShown = false;
  hide();
  weight(0, 0);
}

bool KanelPanel::checked(void) const {
  return check->value() != 0;
}

void KanelPanel::setChecked(bool on) {
  check->value(on ? 1 : 0);
}

void KanelPanel::setCheckCallback(Fl_Callback * cb, void * user) {
  check->callback(cb, user);
}

void KanelPanel::getMinSize(int *width, int *height) const {
  if (!isShown) {
    *width = 0;
    *height = 0;
    return;
  }
  layouter_c::getMinSize(width, height);
}

void KanelPanel::setShown(bool on) {
  if (on == isShown) return;
  isShown = on;
  weight(0, on ? 10 : 0);
  if (on) show(); else hide();

  /* While the table is there, the block it sits in (the solutions) takes most
   * of the height the window gains, as 8 against 1 for its neighbour (the parameter
   * list above, which is mostly empty). Without
   * the table both blocks keep sharing it equally, as before. */
  /* find the outermost tile above this panel and the child of it that holds us */
  Fl_Group * block = nullptr;
  Fl_Group * tab = nullptr;
  for (Fl_Group * g = parent(), * below = nullptr; g; below = g, g = g->parent()) {
    if (dynamic_cast<LFl_Tile *>(g)) { tab = g; block = below; }
  }
  if (tab && block) {
    for (int i = 0; i < tab->children(); i++) {
      layoutable_c * l = dynamic_cast<layoutable_c *>(tab->child(i));
      if (l) l->weight(0, on ? (tab->child(i) == block ? 8 : 1) : 0);
    }
    tab->resize(tab->x(), tab->y(), tab->w(), tab->h());
  }
  if (block)
    block->resize(block->x(), block->y(), block->w(), block->h());
}

void KanelPanel::setRows(const std::vector<KanelTable::row_t> & rows) {
  const bool wasShown = isShown;

  table->setRows(rows);
  setShown(!rows.empty());

  /* The window opens at the smallest size the layout allows, and that size was
   * worked out while this panel took no room. The first time the panel appears
   * the window grows by what the rows are missing, but never past the screen. */
  Fl_Window * win = window();
  if (isShown && !wasShown && win && win->shown()) {
    const int wanted = 10 + table->wantedHeight((unsigned int)rows.size()) + 10;
    int sx, sy, sw, sh;
    Fl::screen_work_area(sx, sy, sw, sh, win->x() + win->w() / 2, win->y() + win->h() / 2);
    const int room = sy + sh - win->y() - (win->decorated_h() - win->h());

    /* the panel gets only its share of what the window grows by, so grow in
     * steps until it has what it wants or the screen is full */
    for (int step = 0; step < 6 && h() < wanted && win->h() < room; step++) {
      int grow = (wanted - h()) * 2;
      if (win->h() + grow > room) grow = room - win->h();
      win->size(win->w(), win->h() + grow);
    }
  }
}

void KanelPanel::clear(void) {
  setRows({});
}

void KanelPanel::setAssembly(const problem_c & pr, const assembly_c & assm) {
  std::vector<KanelTable::row_t> out;

  for (const kanelRow_t & k : kanelRowsOfAssembly(pr, assm)) {
    KanelTable::row_t row;
    row.shape = k.shape;
    row.kanel = k.kanel;
    row.count = k.count;

    char txt[200];
    const voxel_c * v = pr.getPartShape(pr.getPartIdForShape(k.shape));
    if (v->getName().length())
      snprintf(txt, sizeof(txt), "S%u - %s", k.shape+1, v->getName().c_str());
    else
      snprintf(txt, sizeof(txt), "S%u", k.shape+1);
    row.name = txt;

    out.push_back(row);
  }

  setRows(out);
}
