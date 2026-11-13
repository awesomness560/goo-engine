#include "BKE_context.hh"
#include "BLI_rect.h"
#include "DNA_screen_types.h"
#include "DNA_space_types.h"
#include "DNA_windowmanager_types.h"
#include "ED_screen.hh"
#include "RNA_access.hh"
#include "RNA_define.hh"
#include "RNA_types.hh"
#include "UI_view2d.hh"
#include "WM_types.hh"
#include "intern/rna_internal_types.hh"
#include "refboard_intern.hh"
#include <cfloat>

namespace blender::ed::refboard {

bool refboard_poll(bContext *C)
{
  const ScrArea *area = CTX_wm_area(C);
  return area != nullptr && area->spacetype == SPACE_REFBOARD;
}

// Turn the region coords into coords the board understands
float2 region_to_board(const ARegion &region, float2 point)
{
  float view_x = 0.0f, view_y = 0.0f;
  UI_view2d_region_to_view(&region.v2d, point.x, point.y, &view_x, &view_y);
  float2 coords = {view_x, view_y};
  return view_to_board(coords);
}

static int view_reset_exec(bContext *C, wmOperator * /* op */)
{
  ARegion *region = CTX_wm_region(C);

  rctf cur;
  BLI_rctf_init(
      &cur, -region->winx / 2.0f, region->winx / 2.0f, -region->winy / 2.0f, region->winy / 2.0f);

  UI_view2d_smooth_view(C, region, &cur, U.smooth_viewtx);
  return OPERATOR_FINISHED;
}

void REFBOARD_OT_view_reset(wmOperatorType *ot)
{
  ot->name = "Reset View";
  ot->idname = "REFBOARD_OT_view_reset";
  ot->description = "Center the view";

  ot->exec = view_reset_exec;
  ot->poll = refboard_poll;
}

static int add_rect_exec(bContext *C, wmOperator *op)
{
  // Grab the coords
  float2 coords = {0, 0};
  RNA_float_get_array(op->ptr, "location", coords);

  // Grab the board
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return OPERATOR_CANCELLED;
  }
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);

  // Add the item
  add_item(runtime.board, coords);
  ED_region_tag_redraw(CTX_wm_region(C));
  return OPERATOR_FINISHED;
}

static int add_rect_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);

  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));
  RNA_float_set_array(op->ptr, "location", coords);
  return add_rect_exec(C, op);
}

void REFBOARD_OT_add_rect(wmOperatorType *ot)
{
  ot->name = "Add Rectangle";
  ot->idname = "REFBOARD_OT_add_rect";
  ot->description = "Add Rectangle to board";

  ot->poll = refboard_poll;
  ot->exec = add_rect_exec;
  ot->invoke = add_rect_invoke;
  PropertyRNA *prop = RNA_def_float_vector(ot->srna,
                                           "location",
                                           2,
                                           nullptr,
                                           -FLT_MAX,
                                           FLT_MAX,
                                           "Location",
                                           "Center of the new item in board units",
                                           -FLT_MAX,
                                           FLT_MAX);
  RNA_def_property_flag(prop, PROP_SKIP_SAVE);
}

}  // namespace blender::ed::refboard
