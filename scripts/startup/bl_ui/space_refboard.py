# SPDX-License-Identifier: GPL-2.0-or-later
import bpy
from bpy.types import Header, Menu, FileHandler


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


class REFBOARD_FH_image(FileHandler):
    bl_idname = "REFBOARD_FH_image"
    bl_label = "Add image to Ref Board"
    bl_import_operator = "refboard.add_image"
    bl_file_extensions = ";".join(bpy.path.extensions_image)

    @classmethod
    def poll_drop(cls, context):
        return (
            (context.area is not None)
            and (context.area.type == "REFBOARD")
            and (context.region is not None)
            and (context.region.type == "WINDOW")
        )


classes = (
    REFBOARD_HT_header,
    REFBOARD_MT_editor_menus,
    REFBOARD_MT_view,
    REFBOARD_MT_add,
    REFBOARD_FH_image,
)

if __name__ == "__main__":  # only for live edit.
    from bpy.utils import register_class

    for cls in classes:
        register_class(cls)
