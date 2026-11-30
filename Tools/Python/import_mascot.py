"""Imports Branding/mascot-orange.png as /Game/Art/T_Mascot (UI texture), then rebuilds DA_Art so it is referenced (cooked).

Run: powershell -File Tools/RunPython.ps1 Tools/Python/import_mascot.py
"""
import os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "Branding", "mascot-orange.png"))

t = unreal.AssetImportTask()
t.filename = SRC
t.destination_path = "/Game/Art"
t.destination_name = "T_Mascot"
t.replace_existing = True
t.automated = True
t.save = False
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])

tex = unreal.load_asset("/Game/Art/T_Mascot")
if tex is None:
    unreal.log_error("[import_mascot] import failed")
else:
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    unreal.log("[import_mascot] imported /Game/Art/T_Mascot")

exec(open(os.path.join(HERE, "make_assets.py"), encoding="utf-8").read())
