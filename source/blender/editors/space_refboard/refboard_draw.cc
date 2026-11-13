
#include "BLI_math_vector_types.hh"
#include "GPU_immediate.hh"
#include "GPU_immediate_util.hh"
#include "GPU_state.hh"
#include "UI_interface_c.hh"
#include "UI_resources.hh"
#include "glsl_preprocess/glsl_preprocess.hh"
#include "refboard_board.hh"
#include "refboard_intern.hh"

namespace blender::ed::refboard {
// void draw_item(const Item &item)
// {
//   const float2 half = item.size * 0.5f;
//   const float2 min = board_to_view(item.position - half);
//   const float2 max = board_to_view(item.position + half);
//
//   uint pos = GPU_vertformat_attr_add(immVertexFormat(), "pos", GPU_COMP_F32, 2,
//   GPU_FETCH_FLOAT); immBindBuiltinProgram(GPU_SHADER_3D_UNIFORM_COLOR); if (item.isSelected) {
//     immUniformThemeColor(TH_SELECT);
//     GPU_line_width(4.0f);
//     imm_draw_box_wire_2d(pos, min.x, min.y, max.x, max.y);
//     GPU_line_width(1.0f);
//   }
//   immUniformColor4fv(item.color);
//   immRectf(pos, min.x, min.y, max.x, max.y);
//   immUnbindProgram();
// }
void draw_item(const Item &item)
{
  const float2 half = item.size * 0.5f;
  const float2 min = board_to_view(item.position - half);
  const float2 max = board_to_view(item.position + half);

  const rctf rect = {min.x, max.x, min.y, max.y};

  float outline_color[4];
  const float *outline = nullptr;

  if (item.isSelected) {
    UI_GetThemeColor4fv(TH_SELECT, outline_color);
    outline = outline_color;
  }

  UI_draw_roundbox_corner_set(UI_CNR_ALL);
  UI_draw_roundbox_4fv_ex(&rect, item.color, nullptr, 0.0f, outline, 2.0f, 4.0f);
}
void draw_board(const Board &board)
{
  for (const Item item : board.items) {
    draw_item(item);
  }
}
}  // namespace blender::ed::refboard
