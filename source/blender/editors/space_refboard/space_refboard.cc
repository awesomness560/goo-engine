/* SPDX-License-Identifier: GPL-2.0-or-later */

/** \file
 * \ingroup sprefboard
 *
 * Ref Board: space type, regions and registration.
 */

#include "BKE_context.hh"
#include "DNA_screen_types.h"
#include "DNA_userdef_types.h"
#include "DNA_view2d_types.h"
#include "DNA_windowmanager_types.h"
#include "MEM_guardedalloc.h"

#include "BLI_listbase.h"
#include "BLI_string.h"

#include "DNA_space_types.h"

#include "BKE_screen.hh"

#include "ED_screen.hh"
#include "ED_space_api.hh"

#include "UI_resources.hh"

#include "BLO_read_write.hh"

#include "UI_view2d.hh"
#include "WM_api.hh"
#include "WM_keymap.hh"
#include "WM_types.hh"

#include "refboard_intern.hh"

namespace blender::ed::refboard {

/* -------------------------------------------------------------------- */
/** \name Space callbacks
 * \{ */

static SpaceLink *refboard_create(const ScrArea * /*area*/, const Scene * /*scene*/)
{
  SpaceRefBoard *srb = MEM_cnew<SpaceRefBoard>("SpaceRefBoard");
  srb->spacetype = SPACE_REFBOARD;

  // Header region
  ARegion *region = BKE_area_region_new();
  BLI_addtail(&srb->regionbase, region);
  region->regiontype = RGN_TYPE_HEADER;
  region->alignment = RGN_ALIGN_TOP;

  // Main region
  region = BKE_area_region_new();
  BLI_addtail(&srb->regionbase, region);
  region->regiontype = RGN_TYPE_WINDOW;

  region->v2d.tot.xmin = -12.8f * U.widget_unit;
  region->v2d.tot.ymin = -12.8f * U.widget_unit;
  region->v2d.tot.xmax = 38.4f * U.widget_unit;
  region->v2d.tot.ymax = 38.4f * U.widget_unit;

  region->v2d.cur = region->v2d.tot;

  region->v2d.min[0] = 1.0f;
  region->v2d.min[1] = 1.0f;

  region->v2d.max[0] = 32000.0f;
  region->v2d.max[1] = 32000.0f;

  region->v2d.minzoom = 0.05f;
  region->v2d.maxzoom = 2.31f;

  region->v2d.scroll = (V2D_SCROLL_RIGHT | V2D_SCROLL_BOTTOM);
  region->v2d.keepzoom = V2D_LIMITZOOM | V2D_KEEPASPECT;
  region->v2d.keeptot = 0;

  return reinterpret_cast<SpaceLink *>(srb);
}

// Frees what the space owns
static void refboard_free(SpaceLink *sl)
{
  SpaceRefBoard *srb = reinterpret_cast<SpaceRefBoard *>(sl);
  MEM_delete(srb->runtime);
  srb->runtime = nullptr;
}

static void refboard_init(wmWindowManager * /*wm*/, ScrArea * /*area*/) {}

static SpaceLink *refboard_duplicate(SpaceLink *sl)
{
  SpaceRefBoard *srb_new = static_cast<SpaceRefBoard *>(MEM_dupallocN(sl));
  // Copy must not share the old data
  srb_new->runtime = nullptr;
  return reinterpret_cast<SpaceLink *>(srb_new);
}

static void refboard_blend_read_data(BlendDataReader * /*reader*/, SpaceLink *sl)
{
  SpaceRefBoard *srb = reinterpret_cast<SpaceRefBoard *>(sl);
  // Reset old address
  srb->runtime = nullptr;
}

static void refboard_blend_write(BlendWriter *writer, SpaceLink *sl)
{
  BLO_write_struct(writer, SpaceRefBoard, sl);
}

static void refboard_keymap(wmKeyConfig *keyconf)
{
  WM_keymap_ensure(keyconf, "Ref Board", SPACE_REFBOARD, RGN_TYPE_WINDOW);

  // Box select give default Blender keymap
  wmKeyMap *gesture_box = WM_modalkeymap_find(keyconf, "Gesture Box");
  if (gesture_box) {
    WM_modalkeymap_assign(gesture_box, "REFBOARD_OT_select_box");
  }
}

/** \} */

/* -------------------------------------------------------------------- */
/** \name Helper functions
 * * \{ */

SpaceRefBoard_Runtime &ensure_runtime(SpaceRefBoard &srb)
{
  if (srb.runtime == nullptr) {
    srb.runtime = MEM_new<SpaceRefBoard_Runtime>(__func__);
  }
  return *srb.runtime;
}

SpaceRefBoard *refboard_space(const bContext *C)
{
  ScrArea *area = CTX_wm_area(C);
  if (area && area->spacetype == SPACE_REFBOARD) {
    return static_cast<SpaceRefBoard *>(area->spacedata.first);
  }
  return nullptr;
}

Board *board_from_context(const bContext *C)
{
  SpaceRefBoard *refboard = refboard_space(C);
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);
  return &runtime.board;
}

/** \} */

/* -------------------------------------------------------------------- */
/** \name Header region
 scripts/startup/bl_ui/space_refboard.py.
 * \{ */

static void refboard_header_region_init(wmWindowManager * /*wm*/, ARegion *region)
{
  ED_region_header_init(region);
}

/** \} */

/* -------------------------------------------------------------------- */
/** \name Main region
 * \{ */

static void refboard_main_region_draw(const bContext *C, ARegion *region)
{
  View2D *v2d = &region->v2d;
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return;
  }
  const SpaceRefBoard_Runtime &current_runtime = ensure_runtime(*refboard);

  // Set theme to node editor
  bThemeState theme_state;
  UI_Theme_Store(&theme_state);
  UI_SetTheme(SPACE_NODE, RGN_TYPE_WINDOW);

  UI_ThemeClearColor(TH_BACK);

  UI_view2d_view_ortho(v2d);

  // Draw start
  const int grid_levels = UI_GetThemeValueType(TH_NODE_GRID_LEVELS, SPACE_NODE);
  UI_view2d_dot_grid_draw(v2d, TH_GRID, (20.0f * UI_SCALE_FAC), grid_levels);

  draw_board(current_runtime.board, C);

  // Draw end

  UI_view2d_view_restore(C);

  UI_Theme_Restore(&theme_state);
}

static void refboard_main_region_init(wmWindowManager *wm, ARegion *region)
{
  UI_view2d_region_reinit(&region->v2d, V2D_COMMONVIEW_CUSTOM, region->winx, region->winy);
  wmKeyMap *keymap = WM_keymap_ensure(
      wm->defaultconf, "Ref Board", SPACE_REFBOARD, RGN_TYPE_WINDOW);
  WM_event_add_keymap_handler_v2d_mask(&region->runtime->handlers, keymap);
}

static void refboard_operatortypes()
{
  WM_operatortype_append(REFBOARD_OT_view_reset);
  WM_operatortype_append(REFBOARD_OT_add_rect);
  WM_operatortype_append(REFBOARD_OT_select);
  WM_operatortype_append(REFBOARD_OT_select_box);
  WM_operatortype_append(REFBOARD_OT_delete);
  WM_operatortype_append(REFBOARD_OT_move);
  WM_operatortype_append(REFBOARD_OT_scale);
  WM_operatortype_append(REFBOARD_OT_add_image);
}

/** \} */

/* -------------------------------------------------------------------- */
/** \name Registration
 * \{ */

void register_spacetype()
{
  std::unique_ptr<SpaceType> st = std::make_unique<SpaceType>();
  st->spaceid = SPACE_REFBOARD;
  STRNCPY(st->name, "Ref Board");

  st->create = refboard_create;
  st->free = refboard_free;
  st->init = refboard_init;
  st->duplicate = refboard_duplicate;
  st->blend_read_data = refboard_blend_read_data;
  st->blend_write = refboard_blend_write;
  st->operatortypes = refboard_operatortypes;
  st->keymap = refboard_keymap;

  /* Main region. */
  ARegionType *art = MEM_cnew<ARegionType>("refboard main region");
  art->regionid = RGN_TYPE_WINDOW;
  art->draw = refboard_main_region_draw;
  art->init = refboard_main_region_init;
  art->keymapflag = ED_KEYMAP_VIEW2D;
  BLI_addhead(&st->regiontypes, art);

  /* Header region. */
  art = MEM_cnew<ARegionType>("refboard header region");
  art->regionid = RGN_TYPE_HEADER;
  art->prefsizey = HEADERY;
  art->keymapflag = ED_KEYMAP_UI | ED_KEYMAP_VIEW2D | ED_KEYMAP_HEADER;
  art->init = refboard_header_region_init;
  art->layout = ED_region_header_layout;
  art->draw = ED_region_header_draw;
  BLI_addhead(&st->regiontypes, art);

  BKE_spacetype_register(std::move(st));
}
}  // namespace blender::ed::refboard
