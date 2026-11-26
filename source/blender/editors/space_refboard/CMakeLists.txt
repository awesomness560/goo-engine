# SPDX-License-Identifier: GPL-2.0-or-later

set(INC
  ../include
  ../../makesrna
  ../io
)

set(INC_SYS
)

set(SRC
  space_refboard.cc
  refboard_ops.cc
  refboard_select.cc
  refboard_draw.cc
  refboard_board.cc
  refboard_intern.hh
  refboard_transform.cc
)

set(LIB
  PRIVATE bf::blenkernel
  PRIVATE bf::blenlib
  PRIVATE bf::blenloader
  PRIVATE bf::dna
  PRIVATE bf::gpu
  PRIVATE bf::imbuf
  PRIVATE bf::intern::guardedalloc
  PRIVATE bf::windowmanager
)

blender_add_lib(bf_editor_space_refboard "${SRC}" "${INC}" "${INC_SYS}" "${LIB}")

# dna_type_offsets.h is generated
add_dependencies(bf_editor_space_refboard bf_rna)
