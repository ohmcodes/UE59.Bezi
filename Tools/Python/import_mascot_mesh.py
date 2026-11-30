"""Imports RawAssets/bezi_mascot_smooth.fbx (made by Tools/Blender/smooth_mascot.py from bezi_mascot.blend) as /Game/Art/SM_Mascot (the courier), logs its bounds and material slots, then
rebuilds DA_Art so the mesh is referenced (cooked for the web).

The game colours the mesh itself (dynamic instances of M_Solid / M_Glow per slot), so the FBX's materials are not imported.
Run: powershell -File Tools/RunPython.ps1 Tools/Python/import_mascot_mesh.py
"""
import os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "RawAssets", "bezi_mascot_smooth.fbx"))

ui = unreal.FbxImportUI()
ui.set_editor_property("import_mesh", True)
ui.set_editor_property("import_as_skeletal", False)
ui.set_editor_property("import_materials", False)
ui.set_editor_property("import_textures", False)
ui.set_editor_property("import_animations", False)
ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
smd = ui.get_editor_property("static_mesh_import_data")
smd.set_editor_property("combine_meshes", True)
smd.set_editor_property("generate_lightmap_u_vs", False)
smd.set_editor_property("auto_generate_collision", False)
smd.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)

t = unreal.AssetImportTask()
t.filename = SRC
t.destination_path = "/Game/Art"
t.destination_name = "SM_Mascot"
t.replace_existing = True
t.automated = True
t.save = False
t.options = ui
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])

mesh = unreal.load_asset("/Game/Art/SM_Mascot")
if mesh is None:
    unreal.log_error("[import_mascot_mesh] import failed")
else:
    b = mesh.get_bounds()
    unreal.log(f"[import_mascot_mesh] bounds origin={b.origin} extent={b.box_extent}")
    for i, m in enumerate(mesh.static_materials):
        unreal.log(f"[import_mascot_mesh] slot {i}: {m.material_slot_name}")
    unreal.log(f"[import_mascot_mesh] triangles={mesh.get_num_triangles(0)}")
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)

exec(open(os.path.join(HERE, "make_assets.py"), encoding="utf-8").read())
