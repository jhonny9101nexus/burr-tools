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
#ifndef __KANELPANEL_H__
#define __KANELPANEL_H__

#include "BlockList.h"
#include "Layouter.h"

#include "../lib/kanel.h"

#include <string>
#include <vector>

class LBlockListGroup_c;
class LSeparator_c;

/**
 * The rows of the Kanel table of the Resolution tab: one row per shape of the
 * shown solution with its colour, its name, its Kanel number and how many
 * pieces of it the solution uses. The rows are set by KanelPanel.
 */
class KanelTable : public BlockList {

public:

  struct row_t {
    unsigned int shape;   ///< shape id, for the colour of the row
    std::string  name;    ///< "S3" or "S3 - name"
    int          kanel;
    unsigned int count;
  };

  KanelTable(int x, int y, int w, int h) : BlockList(x, y, w, h) { }

  void setRows(const std::vector<row_t> & r);
  bool empty(void) const { return rows.empty(); }

  /** height that shows the header and up to 6 rows in full */
  int wantedHeight(unsigned int rowCount);

  unsigned int blockNumber(void) override { return (unsigned int)rows.size(); }

protected:

  void blockDraw(unsigned int block, int x, int y) override;
  void blockSize(unsigned int block, unsigned int *w, unsigned int *h) override;
  int headerHeight(void) override;
  void drawHeader(int x, int y, int w, int h) override;

private:

  std::vector<row_t> rows;

  int rowHeight(void);
  void columns(int x, int w, int * nameX, int * nameR, int * kanelR, int * countR);
};

/**
 * Titled Kanel table for the Resolution tab. It takes no room while there is
 * nothing to show (no solution shown, or no shape of it is a burr bar), so the
 * tab looks as it did before.
 */
class KanelPanel : public layouter_c {

public:

  KanelPanel(int x, int y, int w, int h);

  /** show the rows of this assembly; hides the panel if there are none */
  void setAssembly(const problem_c & pr, const assembly_c & assm);

  /** nothing to show */
  void clear(void);

  bool shown(void) const { return isShown; }

  /** the "Mostrar Kanel" checkbox under the table: whether the number is written
   *  on the bars of the 3D view. The panel only holds the box; the owner reacts
   *  to it through the callback. */
  bool checked(void) const;
  void setChecked(bool on);
  void setCheckCallback(Fl_Callback * cb, void * user);

  void getMinSize(int *width, int *height) const override;

private:

  KanelTable * table = nullptr;
  LFl_Check_Button * check = nullptr;
  bool isShown = false;

  void setShown(bool on);
  void setRows(const std::vector<KanelTable::row_t> & rows);
};

#endif
