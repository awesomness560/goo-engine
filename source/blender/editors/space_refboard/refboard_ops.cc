#include "BKE_context.hh"
#include "BKE_image.hh"
#include "BKE_lib_id.hh"
#include "BKE_report.hh"
#include "BLI_rect.h"
#include "DNA_screen_types.h"
#include "DNA_space_types.h"
#include "DNA_windowmanager_types.h"
#include "ED_screen.hh"
#include "RNA_access.hh"
#include "RNA_define.hh"
#include "RNA_types.hh"
#include "UI_view2d.hh"
#include "WM_api.hh"
#include "WM_types.hh"
#include "intern/rna_internal_types.hh"
#include "io_utils.hh"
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

// Helpers
static Item *add_image_item(Board &board, Main *bmain, const char *filepath, float2 position)
{
  Image *image = BKE_image_load_exists(bmain, filepath);
  if (image == nullptr) {
    return nullptr;
  }

  id_us_min(&image->id);         // so only 1 user not 2
  id_fake_user_set(&image->id);  // so that blender doesn't delete

  // Set width and height
  int width, height;
  BKE_image_get_size(image, nullptr, &width, &height);

  // Add the item
  Item &item = add_item(board, position);
  item.image = image;
  item.size = float2(float(width), float(height));
  return &item;
}

// Add Image

static int add_image_exec(bContext *C, wmOperator *op)
{
  // Read filepaths
  const Vector<std::string> paths = io::paths_from_operator_properties(op->ptr);
  Main *bmain = CTX_data_main(C);

  // Grab the coords
  float2 coords = {0, 0};
  RNA_float_get_array(op->ptr, "location", coords);

  // Grab the board
  Board *board = board_from_context(C);
  if (board == nullptr) {  // Sanity check
    return OPERATOR_CANCELLED;
  }

  deselect_all(*board);

  float x = coords.x;
  bool was_anything_added = false;
  for (const std::string &filepath : paths) {
    Item *item = add_image_item(*board, bmain, filepath.c_str(), coords);
    if (item == nullptr) {
      BKE_reportf(op->reports, RPT_WARNING, "Cannot read image at %s", filepath.c_str());
      continue;
    }
    item->isSelected = true;
    item->position.x = x + item->size.x * 0.5f;
    x += item->size.x + 20.0f;
    was_anything_added = true;
  }

  if (was_anything_added == false) {
    return OPERATOR_CANCELLED;
  }

  ED_region_tag_redraw(CTX_wm_region(C));
  return OPERATOR_FINISHED;
}

static int add_image_invoke(bContext *C, wmOperator *op, const wmEvent *event)
{
  ARegion *region = CTX_wm_region(C);

  // Set mouse pos
  float2 coords = region_to_board(*region, float2(event->mval[0], event->mval[1]));
  RNA_float_set_array(op->ptr, "location", coords);

  // Drag and drop?
  if (RNA_struct_property_is_set(op->ptr, "filepath")) {
    return add_image_exec(C, op);
  }

  // Choose
  return WM_operator_filesel(C, op, event);
}

void REFBOARD_OT_add_image(wmOperatorType *ot)
{
  ot->name = "Add Image";
  ot->idname = "REFBOARD_OT_add_image";
  ot->description = "Add an image from file";

  ot->poll = refboard_poll;
  ot->exec = add_image_exec;
  ot->invoke = add_image_invoke;
  ot->flag = OPTYPE_REGISTER;

  WM_operator_properties_filesel(ot,
                                 FILE_TYPE_FOLDER | FILE_TYPE_IMAGE, /* show folders and images */
                                 FILE_SPECIAL,
                                 FILE_OPENFILE,
                                 WM_FILESEL_FILEPATH | WM_FILESEL_RELPATH | WM_FILESEL_DIRECTORY |
                                     WM_FILESEL_FILES,
                                 FILE_DEFAULTDISPLAY,
                                 FILE_SORT_DEFAULT);

  // location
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
