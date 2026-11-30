"""Imports the UI textures, then rebuilds DA_Art so they are referenced (cooked for the web):
  RawAssets/Icons/icon_<part>.png  -> /Game/Art/UI/T_Icon_<part>   (Tools/MakeIcons.ps1)
  RawAssets/Thumbs/thumb_NN.png    -> /Game/Art/UI/T_Thumb_NN      (Tools/MakeThumbs.ps1)

Run: powershell -File Tools/RunPython.ps1 Tools/Python/import_ui_textures.py
"""
import os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
RAW = os.path.normpath(os.path.join(HERE, "..", "..", "RawAssets"))

tasks = []
for folder, prefix, strip in (("Icons", "T_Icon_", "icon_"), ("Thumbs", "T_Thumb_", "thumb_")):
    src = os.path.join(RAW, folder)
    if not os.path.isdir(src):
        continue
    for f in sorted(os.listdir(src)):
        if not f.lower().endswith(".png"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(src, f)
        t.destination_path = "/Game/Art/UI"
        t.destination_name = prefix + os.path.splitext(f)[0][len(strip):]
        t.replace_existing = True
        t.automated = True
        t.save = False
        tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

for t in tasks:
    tex = unreal.load_asset(f"/Game/Art/UI/{t.destination_name}")
    if tex is None:
        unreal.log_error(f"[import_ui_textures] failed {t.destination_name}")
        continue
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
unreal.log(f"[import_ui_textures] imported {len(tasks)} textures")

exec(open(os.path.join(HERE, "make_assets.py"), encoding="utf-8").read())
