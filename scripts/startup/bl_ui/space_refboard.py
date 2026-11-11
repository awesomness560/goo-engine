# SPDX-License-Identifier: GPL-2.0-or-later

from bpy.types import Header


class REFBOARD_HT_header(Header):
    bl_space_type = "REFBOARD"

    def draw(self, context):
        layout = self.layout
        layout.template_header()


classes = (REFBOARD_HT_header,)

if __name__ == "__main__":  # only for live edit.
    from bpy.utils import register_class

    for cls in classes:
        register_class(cls)
