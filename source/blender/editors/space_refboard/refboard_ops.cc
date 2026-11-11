#include "BKE_context.hh"
#include "BLI_rect.h"
#include "DNA_screen_types.h"
#include "DNA_space_types.h"
#include "DNA_windowmanager_types.h"
#include "UI_view2d.hh"
#include "WM_types.hh"
#include "refboard_intern.hh"

namespace blender::ed::refboard {

static bool refboard_poll(bContext *C)
{
  const ScrArea *area = CTX_wm_area(C);
  return area != nullptr && area->spacetype == SPACE_REFBOARD;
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

}  // namespace blender::ed::refboard
