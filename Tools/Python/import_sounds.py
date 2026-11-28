"""Imports RawAssets/Audio/*.wav as /Game/Audio/S_* sound waves, then rebuilds DA_Art so they are referenced (cooked).

Run: powershell -File Tools/RunPython.ps1 Tools/Python/import_sounds.py
"""
import os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "RawAssets", "Audio"))

tasks = []
for f in sorted(os.listdir(SRC)):
    if not f.lower().endswith(".wav"):
        continue
    t = unreal.AssetImportTask()
    t.filename = os.path.join(SRC, f)
    t.destination_path = "/Game/Audio"
    t.destination_name = os.path.splitext(f)[0]
    t.replace_existing = True
    t.automated = True
    t.save = False
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

for t in tasks:
    path = f"/Game/Audio/{t.destination_name}"
    snd = unreal.load_asset(path)
    if snd is None:
        unreal.log_error(f"[import_sounds] failed {path}")
        continue
    if t.destination_name == "S_music":
        snd.set_editor_property("looping", True)
        snd.set_editor_property("volume", 0.55)
    unreal.EditorAssetLibrary.save_loaded_asset(snd)
    unreal.log(f"[import_sounds] imported {path}")

# Re-run the art set builder so DA_Art picks up the sounds.
exec(open(os.path.join(HERE, "make_assets.py"), encoding="utf-8").read())
