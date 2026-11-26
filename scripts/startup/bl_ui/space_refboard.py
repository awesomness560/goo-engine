# SPDX-License-Identifier: GPL-2.0-or-later
from bpy.types import Header, Menu


class REFBOARD_HT_header(Header):
    bl_space_type = "REFBOARD"

    def draw(self, context):
        layout = self.layout

        layout.template_header()
        REFBOARD_MT_editor_menus.draw_collapsible(context, layout)


class REFBOARD_MT_editor_menus(Menu):
    # The header's menu bar
    bl_idname = "REFBOARD_MT_editor_menus"
    bl_label = ""

    def draw(self, _context):
        layout = self.layout
        layout.menu("REFBOARD_MT_view")
        layout.menu("REFBOARD_MT_add")


class REFBOARD_MT_view(Menu):
    bl_label = "View"

    def draw(self, _context):
        layout = self.layout
        layout.operator("refboard.view_reset")


class REFBOARD_MT_add(Menu):
    bl_label = "Add"

    def draw(self, _context):
        layout = self.layout
        layout.operator_context = "INVOKE_REGION_WIN"
        layout.operator("refboard.add_rect", text="Rectangle", icon="MESH_PLANE")
        layout.operator("refboard.add_image", text="Image", icon="IMAGE_DATA")


classes = (
    REFBOARD_HT_header,
    REFBOARD_MT_editor_menus,
    REFBOARD_MT_view,
    REFBOARD_MT_add,
)

if __name__ == "__main__":  # only for live edit.
    from bpy.utils import register_class

    for cls in classes:
        register_class(cls)
