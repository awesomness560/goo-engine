/* SPDX-License-Identifier: GPL-2.0-or-later */

/** \file
 * \ingroup sprefboard
 *
 * Declarations shared between the Ref Board's own files.
 */

#pragma once

/**
 * Data that only exists while Blender runs: never saved, rebuilt as needed.
 * Declared (not defined) in DNA_space_types.h, so it lives outside the namespace.
 */
struct SpaceRefBoard_Runtime {};

namespace blender::ed::refboard {

}  // namespace blender::ed::refboard
