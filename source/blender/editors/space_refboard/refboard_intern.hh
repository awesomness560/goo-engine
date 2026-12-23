/* SPDX-License-Identifier: GPL-2.0-or-later */

/** \file
 * \ingroup sprefboard
 *
 * Declarations shared between the Ref Board's own files.
 */

#pragma once

/**
 * Data that only exists while Blender runs
 */
#include "BLI_math_vector_types.hh"
#include "DNA_space_types.h"
#include "refboard_board.hh"
struct wmOperatorType;
struct bContext;
struct ARegion;

struct SpaceRefBoard_Runtime {
  blender::ed::refboard::Board board;
};

namespace blender::ed::refboard {
// Opereators
void REFBOARD_OT_view_reset(wmOperatorType *ot);
void REFBOARD_OT_add_rect(wmOperatorType *ot);
void REFBOARD_OT_select(wmOperatorType *ot);
void REFBOARD_OT_select_box(wmOperatorType *ot);
void REFBOARD_OT_delete(wmOperatorType *ot);
void REFBOARD_OT_move(wmOperatorType *ot);
void REFBOARD_OT_scale(wmOperatorType *ot);
void REFBOARD_OT_add_image(wmOperatorType *ot);

void draw_board(const Board &board, const bContext *C);
bool refboard_poll(bContext *C);
float2 region_to_board(const ARegion &region, float2 point);
void deselect_all(Board &board);
void remove_selected(Board &board);
bool has_selected(const Board &board);
bool board_uses_image(const Board &board, const Image *image);

Item *find_item_at(Board &board, float2 position);
rctf item_bounds(const Item &item);
Item *find_item_by_id(Board &board, int id);
Board *board_from_context(const bContext *C);

// Makes sure runtime exists (if not allocate it)
SpaceRefBoard_Runtime &ensure_runtime(SpaceRefBoard &srb);
SpaceRefBoard *refboard_space(const bContext *C);

inline float2 board_to_view(const float2 &p)
{
  return p * UI_SCALE_FAC;
}

inline float2 view_to_board(const float2 &p)
{
  return p / UI_SCALE_FAC;
}
}  // namespace blender::ed::refboard
