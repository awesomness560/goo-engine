#include "BKE_context.hh"
#include "BLI_math_base.hh"
#include "BLI_math_vector.hh"
#include "BLI_math_vector_types.hh"
#include "BLI_rect.h"
#include "DNA_screen_types.h"
#include "DNA_windowmanager_types.h"
#include "ED_screen.hh"
#include "MEM_guardedalloc.h"
#include "RNA_access.hh"
#include "RNA_define.hh"
#include "WM_api.hh"
#include "WM_types.hh"
#include "refboard_board.hh"
#include "refboard_intern.hh"
#include <algorithm>

namespace blender::ed::refboard {

struct MoveItem {
  int id;
  float2 start_position;
};

struct MoveData {
  float2 mouse_start;
  Vector<MoveItem> items;
  bool release_confirm;
};

struct ScaleItem {
  int id;
  float2 start_position;
  float2 start_scale;
};

struct ScaleData {
  float2 pivot;
  float start_distance;
  Vector<ScaleItem> items;
};

// Helpers

static void move_apply(Board &board, const MoveData &data, float2 mouse_now)
{
  for (const MoveItem &move_item : data.items) {
    Item *item = find_item_by_id(board, move_item.id);
    // Skip if null
    if (item == nullptr) {
      continue;
    }
    item->position = move_item.start_position + (mouse_now - data.mouse_start);
  }
}

static void move_restore(Board &board, const MoveData &data)
{
  for (MoveItem move_item : data.items) {
    Item *item = find_item_by_id(board, move_item.id);
    // Skip if null
    if (item == nullptr) {
      continue;
    }
    item->position = move_item.start_position;
  }
}

static void move_end(bContext *C, wmOperator *op)
{
  // Restore cursor
  wmWindow *win = CTX_wm_window(C);
  WM_cursor_modal_restore(win);
  // Free memory
  MoveData *data = static_cast<MoveData *>(op->customdata);
  MEM_delete(data);
  op->customdata = nullptr;
}

static int move_modal(bContext *C, wmOperator *op, const wmEvent *event)
{
  // Grab data
  MoveData *data = static_cast<MoveData *>(op->customdata);
  Board *board = board_from_context(C);
  ARegion *region = CTX_wm_region(C);
  if (board == nullptr) {
    move_end(C, op);
    return OPERATOR_CANCELLED;
  }

  switch (event->type) {
    case MOUSEMOVE: {
      const float2 mouse_now = region_to_board(*region, float2(event->mval[0], event->mval[1]));
      move_apply(*board, *data, mouse_now);
      ED_region_tag_redraw(region);
      break;
    }
    case LEFTMOUSE:
    case EVT_RETKEY:
      if (event->val == (data->release_confirm ? KM_RELEASE : KM_PRESS)) {
        move_end(C, op);
        ED_region_tag_redraw(region);
        return OPERATOR_FINISHED;
      }
      break;
    case RIGHTMOUSE:
    case EVT_ESCKEY:
      if (event->val == KM_PRESS) {
        move_restore(*board, *data);
        move_end(C, op);
        ED_region_tag_redraw(region);
        return OPERATOR_CANCELLED;
      }
      break;
  }

  return OPERATOR_RUNNING_MODAL;
}

static int move_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);
  const bool tweak = RNA_boolean_get(op->ptr, "tweak");  // Dragging?

  Board *board = board_from_context(C);
  if (board == nullptr) {
    return OPERATOR_CANCELLED;
  }

  // Get mouse start pos
  float2 mouse;
  if (tweak) {
    mouse = float2(event->prev_press_xy[0] - region->winrct.xmin,
                   event->prev_press_xy[1] - region->winrct.ymin);
  }
  else {
    mouse = float2(event->mval[0], event->mval[1]);
  }
  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));

  // Dragging
  if (tweak) {
    Item *item_under = find_item_at(*board, coords);
    if (item_under == nullptr) {  // Sanity check
      return OPERATOR_CANCELLED | OPERATOR_PASS_THROUGH;
    }

    if (!item_under->isSelected) {
      deselect_all(*board);
      item_under->isSelected = true;
    }

    // Bring to front
    std::stable_partition(board->items.begin(), board->items.end(), [](const Item &item) {
      return !item.isSelected;
    });
  }

  // Do you even have anything selected?
  if (!has_selected(*board)) {
    return OPERATOR_CANCELLED;
  }

  // Set the move data storage
  MoveData *move_data = MEM_new<MoveData>(__func__);
  move_data->release_confirm = tweak;
  move_data->mouse_start = coords;
  for (Item &item : board->items) {
    if (item.isSelected) {
      move_data->items.append({item.id, item.position});
    }
  }

  // Set cursor
  wmWindow *win = CTX_wm_window(C);
  WM_cursor_modal_set(win, WM_CURSOR_NSEW_SCROLL);

  // Pass data
  op->customdata = move_data;
  WM_event_add_modal_handler(C, op);
  return OPERATOR_RUNNING_MODAL;
}

static void move_cancel(bContext *C, wmOperator *op)
{
  Board *board = board_from_context(C);
  if (board != nullptr) {
    move_restore(*board, *static_cast<MoveData *>(op->customdata));
  }
  move_end(C, op);
}

void REFBOARD_OT_move(wmOperatorType *ot)
{
  ot->name = "Move item";
  ot->idname = "REFBOARD_OT_move";
  ot->description = "Move an item on the board";

  ot->poll = refboard_poll;
  ot->invoke = move_invoke;
  ot->modal = move_modal;
  ot->cancel = move_cancel;

  ot->flag = OPTYPE_BLOCKING | OPTYPE_GRAB_CURSOR_XY;
  PropertyRNA *prop = RNA_def_boolean(
      ot->srna, "tweak", false, "Tweak", "Only start when mouse is over item");
  RNA_def_property_flag(prop, PROP_SKIP_SAVE);
}

/* -------------------------------------------------------------------- */
/** \name Scale
 * \{ */

// Helpers

static void scale_apply(Board &board, const ScaleData &data, float2 mouse_now)
{
  float factor = math::distance(mouse_now, data.pivot) / data.start_distance;
  for (const ScaleItem &scale_item : data.items) {
    Item *item = find_item_by_id(board, scale_item.id);
    // Skip if null
    if (item == nullptr) {
      continue;
    }
    item->position = data.pivot + (scale_item.start_position - data.pivot) * factor;
    item->scale = scale_item.start_scale * factor;
  }
}

static void scale_restore(Board &board, const ScaleData &data)
{
  for (const ScaleItem &scale_item : data.items) {
    Item *item = find_item_by_id(board, scale_item.id);
    // Skip if null
    if (item == nullptr) {
      continue;
    }
    item->position = scale_item.start_position;
    item->scale = scale_item.start_scale;
  }
}

static void scale_end(bContext *C, wmOperator *op)
{
  // Restore cursor
  wmWindow *win = CTX_wm_window(C);
  WM_cursor_modal_restore(win);
  // Free memory
  ScaleData *data = static_cast<ScaleData *>(op->customdata);
  MEM_delete(data);
  op->customdata = nullptr;
}

static int scale_modal(bContext *C, wmOperator *op, const wmEvent *event)
{
  // Grab data
  ScaleData *data = static_cast<ScaleData *>(op->customdata);
  Board *board = board_from_context(C);
  ARegion *region = CTX_wm_region(C);
  if (board == nullptr) {
    move_end(C, op);
    return OPERATOR_CANCELLED;
  }

  switch (event->type) {
    case MOUSEMOVE: {
      const float2 mouse_now = region_to_board(*region, float2(event->mval[0], event->mval[1]));
      scale_apply(*board, *data, mouse_now);
      ED_region_tag_redraw(region);
      break;
    }
    case LEFTMOUSE:
    case EVT_RETKEY:
      if (event->val == KM_PRESS) {
        scale_end(C, op);
        ED_region_tag_redraw(region);
        return OPERATOR_FINISHED;
      }
      break;
    case RIGHTMOUSE:
    case EVT_ESCKEY:
      if (event->val == KM_PRESS) {
        scale_restore(*board, *data);
        scale_end(C, op);
        ED_region_tag_redraw(region);
        return OPERATOR_CANCELLED;
      }
      break;
  }

  return OPERATOR_RUNNING_MODAL;
}

static int scale_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);

  Board *board = board_from_context(C);
  if (board == nullptr) {
    return OPERATOR_CANCELLED;
  }

  // Get mouse start pos
  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));

  // Do you even have anything selected?
  if (!has_selected(*board)) {
    return OPERATOR_CANCELLED;
  }

  // Set the scale data storage
  ScaleData *scale_data = MEM_new<ScaleData>(__func__);
  rctf selection_bounds;  // Selection bounding box
  BLI_rctf_init_minmax(&selection_bounds);
  for (Item &item : board->items) {
    if (item.isSelected) {
      scale_data->items.append({item.id, item.position, item.scale});

      // Set selection box bounds
      const rctf bounds = item_bounds(item);
      BLI_rctf_union(&selection_bounds, &bounds);
    }
  }

  const float2 pivot = {BLI_rctf_cent_x(&selection_bounds), BLI_rctf_cent_y(&selection_bounds)};
  scale_data->pivot = pivot;
  scale_data->start_distance = math::distance(coords, pivot);
  scale_data->start_distance = std::max(scale_data->start_distance, 1.0f);

  // Set cursor
  wmWindow *win = CTX_wm_window(C);
  WM_cursor_modal_set(win, WM_CURSOR_NSEW_SCROLL);

  // Pass data
  op->customdata = scale_data;
  WM_event_add_modal_handler(C, op);
  return OPERATOR_RUNNING_MODAL;
}

static void scale_cancel(bContext *C, wmOperator *op)
{
  Board *board = board_from_context(C);
  if (board != nullptr) {
    scale_restore(*board, *static_cast<ScaleData *>(op->customdata));
  }
  scale_end(C, op);
}

void REFBOARD_OT_scale(wmOperatorType *ot)
{
  ot->name = "Scale item";
  ot->idname = "REFBOARD_OT_scale";
  ot->description = "Scale an item on the board";

  ot->poll = refboard_poll;
  ot->invoke = scale_invoke;
  ot->modal = scale_modal;
  ot->cancel = scale_cancel;

  ot->flag = OPTYPE_BLOCKING | OPTYPE_GRAB_CURSOR_XY;
}

/** \} */

}  // namespace blender::ed::refboard
