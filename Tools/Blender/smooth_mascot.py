"""Blender (headless): smooth-shades the mascot and exports RawAssets/bezi_mascot_smooth.fbx for Unreal.

Smooth by angle (30 degrees) rounds the body and dome while the flat base stays crisp. The original .blend/.fbx are not changed.
Run: blender -b RawAssets/bezi_mascot.blend --python Tools/Blender/smooth_mascot.py
"""
import math
import os
import bpy

out = os.path.join(os.path.dirname(bpy.data.filepath), "bezi_mascot_smooth.fbx")
for o in bpy.data.objects:
    if o.type != 'MESH':
        continue
    bpy.context.view_layer.objects.active = o
    o.select_set(True)
    for p in o.data.polygons:
        p.use_smooth = True
    try:
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(30.0))
    except Exception:
        bpy.ops.object.shade_auto_smooth(angle=math.radians(30.0))

bpy.ops.export_scene.fbx(filepath=out, use_selection=False, apply_unit_scale=True, use_mesh_modifiers=True,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
print(f"[smooth_mascot] exported {out}")
