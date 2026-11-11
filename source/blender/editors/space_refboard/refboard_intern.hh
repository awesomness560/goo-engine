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
#include "DNA_userdef_types.h"
struct wmOperatorType;

struct SpaceRefBoard_Runtime {};

namespace blender::ed::refboard {
void REFBOARD_OT_view_reset(wmOperatorType *ot);

inline float2 board_to_view(const float2 &p)
{
  return p * UI_SCALE_FAC;
}

inline float2 view_to_board(const float2 &p)
{
  return p / UI_SCALE_FAC;
}

}  // namespace blender::ed::refboard
