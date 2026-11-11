/* SPDX-License-Identifier: GPL-2.0-or-later */

/** \file
 * \ingroup sprefboard
 *
 * Ref Board: space type, regions and registration.
 */

#include "MEM_guardedalloc.h"

#include "BLI_listbase.h"
#include "BLI_string.h"

#include "DNA_space_types.h"

#include "BKE_screen.hh"

#include "ED_screen.hh"
#include "ED_space_api.hh"

#include "UI_resources.hh"

#include "BLO_read_write.hh"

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

static void refboard_main_region_draw(const bContext * /*C*/, ARegion * /*region*/)
{
  UI_ThemeClearColor(TH_BACK);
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

  /* Main region. */
  ARegionType *art = MEM_cnew<ARegionType>("refboard main region");
  art->regionid = RGN_TYPE_WINDOW;
  art->draw = refboard_main_region_draw;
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
