
#include "BKE_image.hh"
#include "BLI_math_vector_types.hh"
#include "GPU_immediate.hh"
#include "GPU_matrix.hh"
#include "GPU_state.hh"
#include "GPU_texture.hh"
#include "GPU_vertex_format.hh"
#include "IMB_colormanagement.hh"
#include "UI_interface_c.hh"
#include "UI_resources.hh"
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
void draw_item(const Item &item, const bContext *C)
{
  const float2 half = board_to_view(item.size * 0.5f);
  const float2 center = board_to_view(item.position);
  const rctf rect = {-half.x, half.x, -half.y, half.y};

  float outline_color[4];
  const float *outline = nullptr;

  if (item.isSelected) {
    UI_GetThemeColor4fv(TH_SELECT, outline_color);
    outline = outline_color;
  }

  // Apply transformations
  GPU_matrix_push();
  GPU_matrix_translate_2f(center.x, center.y);
  GPU_matrix_scale_2f(item.scale.x, item.scale.y);

  GPUTexture *texture = nullptr;
  if (item.image) {
    texture = BKE_image_get_gpu_texture(item.image, nullptr);
  }
  // Draw it
  if (item.image != nullptr && texture != nullptr) {

    // idk what this is but I need it for some reason
    GPUVertFormat *format = immVertexFormat();
    const uint pos = GPU_vertformat_attr_add(format, "pos", GPU_COMP_F32, 2, GPU_FETCH_FLOAT);
    const uint texcoord = GPU_vertformat_attr_add(
        format, "texCoord", GPU_COMP_F32, 2, GPU_FETCH_FLOAT);

    // Set alpha mode
    const bool premultiplied = BKE_image_has_gpu_texture_premultiplied_alpha(item.image, nullptr);
    GPU_blend(premultiplied ? GPU_BLEND_ALPHA_PREMULT : GPU_BLEND_ALPHA);

    const bool use_ocio = IMB_colormanagement_setup_glsl_draw_ctx(C, 0.0f, premultiplied);  // if
    // it is diabled for whatever reason
    if (!use_ocio) {
      immBindBuiltinProgram(GPU_SHADER_3D_IMAGE);
      immBindTexture("image", texture);
    }

    GPU_texture_bind(texture, 0);

    // Actual drawing
    immBegin(GPU_PRIM_TRI_FAN, 4);

    immAttr2f(texcoord, 0.0f, 0.0f);
    immVertex2f(pos, rect.xmin, rect.ymin);

    immAttr2f(texcoord, 1.0f, 0.0f);
    immVertex2f(pos, rect.xmax, rect.ymin);

    immAttr2f(texcoord, 1.0f, 1.0f);
    immVertex2f(pos, rect.xmax, rect.ymax);

    immAttr2f(texcoord, 0.0f, 1.0f);
    immVertex2f(pos, rect.xmin, rect.ymax);

    // Cleanup
    immEnd();
    GPU_texture_unbind(texture);
    if (use_ocio) {
      IMB_colormanagement_finish_glsl_draw();
    }
    else {
      immUnbindProgram();
    }

    // Turn off alpha
    GPU_blend(GPU_BLEND_NONE);

    // Set selection outline
    if (outline != nullptr) {
      const float transparent[4] = {0.0f, 0.0f, 0.0f, 0.0f};
      UI_draw_roundbox_corner_set(UI_CNR_ALL);
      UI_draw_roundbox_4fv_ex(&rect, transparent, nullptr, 0.0f, outline, 2.0f, 0.0f);
    }
  }
  else {
    UI_draw_roundbox_corner_set(UI_CNR_ALL);
    UI_draw_roundbox_4fv_ex(&rect, item.color, nullptr, 0.0f, outline, 2.0f, 4.0f);
  }

  GPU_matrix_pop();
}
void draw_board(const Board &board, const bContext *C)
{
  for (const Item &item : board.items) {
    draw_item(item, C);
  }
}
}  // namespace blender::ed::refboard
