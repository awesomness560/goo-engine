#include "BKE_context.hh"
#include "DNA_windowmanager_types.h"
#include "ED_screen.hh"
#include "RNA_access.hh"
#include "RNA_define.hh"
#include "RNA_types.hh"
#include "WM_types.hh"
#include "refboard_intern.hh"
#include <cstdio>
namespace blender::ed::refboard {

static int select_exec(bContext *C, wmOperator *op)
{
  // Grab the coords
  float2 coords = {0, 0};
  RNA_float_get_array(op->ptr, "location", coords);

  // Did they hold Shift?
  bool isExtending = RNA_boolean_get(op->ptr, "extend");

  // Grab the board
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return OPERATOR_CANCELLED;
  }
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);

  // Find the item (if any)
  Item *selected_item = find_item_at(runtime.board, coords);

  if (!isExtending) {
    deselect_all(runtime.board);
  }

  if (selected_item != nullptr) {
    if (isExtending) {
      selected_item->isSelected = !selected_item->isSelected;
    }
    else {
      deselect_all(runtime.board);
      selected_item->isSelected = true;
    }
  }
  ED_region_tag_redraw(CTX_wm_region(C));
  return OPERATOR_FINISHED;
}

static int select_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);

  float2 coords = region_to_board(*region, event->mval);
  RNA_float_set_array(op->ptr, "location", coords);
  return select_exec(C, op);
}

void REFBOARD_OT_select(wmOperatorType *ot)
{
  ot->name = "Select item";
  ot->idname = "REFBOARD_OT_select";
  ot->description = "Select item on board";

  ot->poll = refboard_poll;
  ot->exec = select_exec;
  ot->invoke = select_invoke;
  PropertyRNA *prop_loc = RNA_def_float_vector(ot->srna,
                                               "location",
                                               2,
                                               nullptr,
                                               -FLT_MAX,
                                               FLT_MAX,
                                               "Location",
                                               "Mouse position",
                                               -FLT_MAX,
                                               FLT_MAX);
  RNA_def_property_flag(prop_loc, PROP_SKIP_SAVE);
  PropertyRNA *prop = RNA_def_boolean(
      ot->srna, "extend", false, "Extend", "Toggle item instead of replacing selection");
  RNA_def_property_flag(prop, PROP_SKIP_SAVE);
}

}  // namespace blender::ed::refboard
