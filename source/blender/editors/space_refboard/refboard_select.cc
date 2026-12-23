#include "BKE_context.hh"
#include "BKE_lib_id.hh"
#include "BLI_rect.h"
#include "BLI_set.hh"
#include "DNA_windowmanager_types.h"
#include "ED_screen.hh"
#include "ED_select_utils.hh"
#include "RNA_access.hh"
#include "RNA_define.hh"
#include "RNA_types.hh"
#include "WM_api.hh"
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
  const bool isExtending = RNA_boolean_get(op->ptr, "extend");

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
      selected_item->isSelected = true;
    }
  }
  ED_region_tag_redraw(CTX_wm_region(C));
  return OPERATOR_FINISHED;
}

static int select_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);

  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));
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

static int box_select_exec(bContext *C, wmOperator *op)
{
  ARegion *region = CTX_wm_region(C);
  rctf temp_rect;
  WM_operator_properties_border_to_rctf(op, &temp_rect);

  // Convert to board cords
  const float2 min = region_to_board(*region, float2(temp_rect.xmin, temp_rect.ymin));
  const float2 max = region_to_board(*region, float2(temp_rect.xmax, temp_rect.ymax));
  const rctf board_rect = {min.x, max.x, min.y, max.y};

  // Grab the board
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return OPERATOR_CANCELLED;
  }
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);

  // Check which mode we are in
  const eSelectOp sel_op = (eSelectOp)RNA_enum_get(op->ptr, "mode");
  const bool select = (sel_op != SEL_OP_SUB);
  // If not in any mode
  if (SEL_OP_USE_PRE_DESELECT(sel_op)) {
    deselect_all(runtime.board);
  }

  // Loop through all items and check if they are inside
  for (Item &item : runtime.board.items) {
    const rctf bounds = item_bounds(item);
    if (BLI_rctf_isect(&board_rect, &bounds, nullptr)) {
      item.isSelected = select;
    }
  }

  ED_region_tag_redraw(CTX_wm_region(C));

  return OPERATOR_FINISHED;
}

static int box_select_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return OPERATOR_CANCELLED;
  }
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);
  ARegion *region = CTX_wm_region(C);

  const bool tweak = RNA_boolean_get(op->ptr, "tweak");
  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));

  if (tweak && find_item_at(runtime.board, coords) != nullptr) {
    return OPERATOR_CANCELLED | OPERATOR_PASS_THROUGH;
  }

  return WM_gesture_box_invoke(C, op, event);
}

void REFBOARD_OT_select_box(wmOperatorType *ot)
{
  ot->name = "Box select";
  ot->idname = "REFBOARD_OT_select_box";
  ot->description = "Box select items on the board";

  ot->exec = box_select_exec;
  ot->invoke = box_select_invoke;
  ot->modal = WM_gesture_box_modal;
  ot->cancel = WM_gesture_box_cancel;

  ot->poll = refboard_poll;

  WM_operator_properties_gesture_box(ot);
  WM_operator_properties_select_operation_simple(ot);

  PropertyRNA *prop = RNA_def_boolean(
      ot->srna, "tweak", false, "Tweak", "Only start when mouse is not over an item");
  RNA_def_property_flag(prop, PROP_SKIP_SAVE);
}

void REFBOARD_OT_select_all(wmOperatorType *ot)
{
  ot->name = "Select all";
  ot->idname = "REFBOARD_OT_select_all";
  ot->description = "Select all items on the board";

  ot->poll = refboard_poll;

  WM_operator_properties_select_all(ot);
}

static int delete_exec(bContext *C, wmOperator * /*op*/)
{
  SpaceRefBoard *refboard = refboard_space(C);
  if (refboard == nullptr) {
    return OPERATOR_CANCELLED;
  }
  SpaceRefBoard_Runtime &runtime = ensure_runtime(*refboard);

  // Collect images
  Set<Image *> images;
  for (const Item &item : runtime.board.items) {
    Image *image = item.image;
    if (item.isSelected && image != nullptr) {
      images.add(image);
    }
  }

  remove_selected(runtime.board);

  // Remove fake user?
  for (Image *image : images) {
    if (!board_uses_image(runtime.board, image)) {
      id_fake_user_clear(&image->id);
    }
  }
  ED_region_tag_redraw(CTX_wm_region(C));
  return OPERATOR_FINISHED;
}

static bool delete_poll(bContext *C)
{
  // Does it even exist?
  if (!refboard_poll(C)) {
    return false;
  }

  SpaceRefBoard *refboard = refboard_space(C);
  // Do we have a refboard?
  if (refboard == nullptr) {
    return false;
  }

  SpaceRefBoard_Runtime *runtime = refboard->runtime;
  // Does the runtime exist yet?
  if (runtime == nullptr) {
    return false;
  }

  // Have you selected anything?
  if (!has_selected(runtime->board)) {
    CTX_wm_operator_poll_msg_set(C, "No items selected");
    return false;
  }
  return true;
}

void REFBOARD_OT_delete(wmOperatorType *ot)
{
  ot->name = "Delete item";
  ot->idname = "REFBOARD_OT_delete";
  ot->description = "Delete selected items";

  ot->exec = delete_exec;
  ot->poll = delete_poll;
}

}  // namespace blender::ed::refboard
