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
#include "Images.h"
#include "theme.h"

#include <FL/Fl_Pixmap.H>
#include <FL/Fl_RGB_Image.H>

#define static

#include "images/TB_Color_Brush.xpm"
#include "images/TB_Color_Columns_X.xpm"
#include "images/TB_Color_Columns_Y.xpm"
#include "images/TB_Color_Columns_Z.xpm"
#include "images/TB_Color_Eraser.xpm"
#include "images/TB_Color_Mouse_Drag.xpm"
#include "images/TB_Color_Mouse_Rubber_Band.xpm"
#include "images/TB_Color_Pen_Fixed.xpm"
#include "images/TB_Color_Pen_Variable.xpm"
#include "images/TB_Color_Symmetrical_X.xpm"
#include "images/TB_Color_Symmetrical_Y.xpm"
#include "images/TB_Color_Symmetrical_Z.xpm"
#include "images/TB_Disabled_Brush.xpm"
#include "images/TB_Disabled_Columns_X.xpm"
#include "images/TB_Disabled_Columns_Y.xpm"
#include "images/TB_Disabled_Columns_Z.xpm"
#include "images/TB_Disabled_Eraser.xpm"
#include "images/TB_Disabled_Mouse_Drag.xpm"
#include "images/TB_Disabled_Mouse_Rubber_Band.xpm"
#include "images/TB_Disabled_Pen_Fixed.xpm"
#include "images/TB_Disabled_Pen_Variable.xpm"
#include "images/TB_Disabled_Symmetrical_X.xpm"
#include "images/TB_Disabled_Symmetrical_Y.xpm"
#include "images/TB_Disabled_Symmetrical_Z.xpm"
#include "images/TB_Monochrome_Brush.xpm"
#include "images/TB_Monochrome_Columns_X.xpm"
#include "images/TB_Monochrome_Columns_Y.xpm"
#include "images/TB_Monochrome_Columns_Z.xpm"
#include "images/TB_Monochrome_Eraser.xpm"
#include "images/TB_Monochrome_Mouse_Drag.xpm"
#include "images/TB_Monochrome_Mouse_Rubber_Band.xpm"
#include "images/TB_Monochrome_Pen_Fixed.xpm"
#include "images/TB_Monochrome_Pen_Variable.xpm"
#include "images/TB_Monochrome_Symmetrical_X.xpm"
#include "images/TB_Monochrome_Symmetrical_Y.xpm"
#include "images/TB_Monochrome_Symmetrical_Z.xpm"

#include "images/Transform_Color_Flip_X.xpm"
#include "images/Transform_Color_Flip_Y.xpm"
#include "images/Transform_Color_Flip_Z.xpm"
#include "images/Transform_Color_Nudge_X_Left.xpm"
#include "images/Transform_Color_Nudge_X_Right.xpm"
#include "images/Transform_Color_Nudge_Y_Left.xpm"
#include "images/Transform_Color_Nudge_Y_Right.xpm"
#include "images/Transform_Color_Nudge_Z_Left.xpm"
#include "images/Transform_Color_Nudge_Z_Right.xpm"
#include "images/Transform_Color_Rotate_X_Left.xpm"
#include "images/Transform_Color_Rotate_X_Right.xpm"
#include "images/Transform_Color_Rotate_Y_Left.xpm"
#include "images/Transform_Color_Rotate_Y_Right.xpm"
#include "images/Transform_Color_Rotate_Z_Left.xpm"
#include "images/Transform_Color_Rotate_Z_Right.xpm"
#include "images/Transform_Disabled_Flip_X.xpm"
#include "images/Transform_Disabled_Flip_Y.xpm"
#include "images/Transform_Disabled_Flip_Z.xpm"
#include "images/Transform_Disabled_Nudge_X_Left.xpm"
#include "images/Transform_Disabled_Nudge_X_Right.xpm"
#include "images/Transform_Disabled_Nudge_Y_Left.xpm"
#include "images/Transform_Disabled_Nudge_Y_Right.xpm"
#include "images/Transform_Disabled_Nudge_Z_Left.xpm"
#include "images/Transform_Disabled_Nudge_Z_Right.xpm"
#include "images/Transform_Disabled_Rotate_X_Left.xpm"
#include "images/Transform_Disabled_Rotate_X_Right.xpm"
#include "images/Transform_Disabled_Rotate_Y_Left.xpm"
#include "images/Transform_Disabled_Rotate_Y_Right.xpm"
#include "images/Transform_Disabled_Rotate_Z_Left.xpm"
#include "images/Transform_Disabled_Rotate_Z_Right.xpm"
#include "images/Transform_Monochrome_Flip_X.xpm"
#include "images/Transform_Monochrome_Flip_Y.xpm"
#include "images/Transform_Monochrome_Flip_Z.xpm"
#include "images/Transform_Monochrome_Nudge_X_Left.xpm"
#include "images/Transform_Monochrome_Nudge_X_Right.xpm"
#include "images/Transform_Monochrome_Nudge_Y_Left.xpm"
#include "images/Transform_Monochrome_Nudge_Y_Right.xpm"
#include "images/Transform_Monochrome_Nudge_Z_Left.xpm"
#include "images/Transform_Monochrome_Nudge_Z_Right.xpm"
#include "images/Transform_Monochrome_Rotate_X_Left.xpm"
#include "images/Transform_Monochrome_Rotate_X_Right.xpm"
#include "images/Transform_Monochrome_Rotate_Y_Left.xpm"
#include "images/Transform_Monochrome_Rotate_Y_Right.xpm"
#include "images/Transform_Monochrome_Rotate_Z_Left.xpm"
#include "images/Transform_Monochrome_Rotate_Z_Right.xpm"

#include "images/InOut_Color_Fixed_In.xpm"
#include "images/InOut_Color_Fixed_Out.xpm"
#include "images/InOut_Color_RemoveColor_In.xpm"
#include "images/InOut_Color_RemoveColor_Out.xpm"
#include "images/InOut_Color_Variable_In.xpm"
#include "images/InOut_Color_Variable_Out.xpm"
#include "images/InOut_Disabled_Fixed_In.xpm"
#include "images/InOut_Disabled_Fixed_Out.xpm"
#include "images/InOut_Disabled_RemoveColor_In.xpm"
#include "images/InOut_Disabled_RemoveColor_Out.xpm"
#include "images/InOut_Disabled_Variable_In.xpm"
#include "images/InOut_Disabled_Variable_Out.xpm"
#include "images/InOut_Monochrome_Fixed_In.xpm"
#include "images/InOut_Monochrome_Fixed_Out.xpm"
#include "images/InOut_Monochrome_RemoveColor_In.xpm"
#include "images/InOut_Monochrome_RemoveColor_Out.xpm"
#include "images/InOut_Monochrome_Variable_In.xpm"
#include "images/InOut_Monochrome_Variable_Out.xpm"

#include "images/Grid_Color_Center.xpm"
#include "images/Grid_Color_Minimize.xpm"
#include "images/Grid_Color_Origin.xpm"
#include "images/Grid_Disabled_Center.xpm"
#include "images/Grid_Disabled_Minimize.xpm"
#include "images/Grid_Disabled_Origin.xpm"
#include "images/Grid_Monochrome_Center.xpm"
#include "images/Grid_Monochrome_Minimize.xpm"
#include "images/Grid_Monochrome_Origin.xpm"

#include "images/Rescale_Color_X1.xpm"
#include "images/Rescale_Color_X2.xpm"
#include "images/Rescale_Color_X3.xpm"
#include "images/Rescale_Disabled_X1.xpm"
#include "images/Rescale_Disabled_X2.xpm"
#include "images/Rescale_Disabled_X3.xpm"
#include "images/Rescale_Monochrome_X1.xpm"
#include "images/Rescale_Monochrome_X2.xpm"
#include "images/Rescale_Monochrome_X3.xpm"

#include "images/ViewModeNormal.xpm"
#include "images/ViewModeColor.xpm"
#include "images/ViewMode3D.xpm"
#include "images/ViewMode3DL.xpm"
#include "images/ViewModeInsides.xpm"

#include "images/RenderModeVoxel.xpm"
#include "images/RenderModeEdges.xpm"
#include "images/RenderModeSTL.xpm"
#include "images/RenderModeModern.xpm"

#undef static

/* Put an icon on a light plate with rounded corners. The pixmap's
 * transparent pixels become the plate; the corners stay transparent so the
 * button behind them, and its accent colour when pressed, still shows.
 */
static Fl_Image * onPlate(const Fl_Pixmap & pm) {

  static const unsigned char plate[3] = { 0xD6, 0xDB, 0xE2 };
  const int radius = 3;

  Fl_RGB_Image rgba(&pm, FL_BLACK);   // 4 channels; transparent pixels get alpha 0

  const int w = rgba.data_w();
  const int h = rgba.data_h();
  const int d = rgba.d();
  const int ld = rgba.ld() ? rgba.ld() : w * d;
  const unsigned char * src = (const unsigned char *)rgba.data()[0];

  unsigned char * out = new unsigned char[w * h * 4];

  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {

      const unsigned char * s = src + y * ld + x * d;
      unsigned char * o = out + (y * w + x) * 4;

      bool opaque = (d == 4) ? (s[3] != 0) : true;

      /* outside the rounded rectangle? */
      int cx = (x < radius) ? radius - x : (x >= w - radius) ? x - (w - radius - 1) : 0;
      int cy = (y < radius) ? radius - y : (y >= h - radius) ? y - (h - radius - 1) : 0;
      bool corner = (cx * cx + cy * cy) > radius * radius;

      if (opaque) {
        o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = 255;
      } else if (corner) {
        o[0] = o[1] = o[2] = o[3] = 0;
      } else {
        o[0] = plate[0]; o[1] = plate[1]; o[2] = plate[2]; o[3] = 255;
      }
    }

  Fl_RGB_Image * img = new Fl_RGB_Image(out, w, h, 4);
  img->alloc_array = 1;
  if (pm.w() != w || pm.h() != h)
    img->scale(pm.w(), pm.h(), 0, 1);
  return img;
}

Fl_Image * pixmapList_c::get(const char * data[]) {
  if (theme::dark()) {
    Fl_Pixmap pm(data);
    list.emplace_back(onPlate(pm));
  } else
    list.push_back(std::make_unique<Fl_Pixmap>(data));
  return list.back().get();
}

