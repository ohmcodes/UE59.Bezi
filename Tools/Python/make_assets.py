"""Headless asset bootstrap for Paradox Workshop.

Run: powershell -File Tools/RunPython.ps1 Tools/Python/make_assets.py
Creates (idempotently): /Game/Maps/Workshop, /Game/Art/M_Solid, M_Glow, M_Ghost, DA_Art.
Gameplay actors are spawned from C++, so the map stays empty.
"""
import unreal

ATL = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
ART = "/Game/Art"


def log(msg):
    unreal.log("[make_assets] " + msg)


def new_material(name, shading, blend=unreal.BlendMode.BLEND_OPAQUE):
    path = f"{ART}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mat = ATL.create_asset(name, ART, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", shading)
    mat.set_editor_property("blend_mode", blend)
    # Board tiles are instanced (ISM); without this flag they render with the default material.
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    return mat


def vec_param(mat, name, default, x, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*default))
    return node


def scalar_param(mat, name, default, x, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", default)
    return node


def finish(mat):
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("saved " + mat.get_name())
    return mat


def make_solid():
    mat = new_material("M_Solid", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    color = vec_param(mat, "Color", (0.8, 0.85, 0.9, 1.0), -600, 0)
    glow = scalar_param(mat, "Glow", 0.0, -600, 200)
    rough = scalar_param(mat, "Roughness", 0.55, -600, 350)
    mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 150)
    MEL.connect_material_expressions(color, "", mul, "A")
    MEL.connect_material_expressions(glow, "", mul, "B")
    MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    return finish(mat)


def make_glow():
    mat = new_material("M_Glow", unreal.MaterialShadingModel.MSM_UNLIT)
    color = vec_param(mat, "Color", (0.3, 0.8, 1.0, 1.0), -600, 0)
    glow = scalar_param(mat, "Glow", 1.0, -600, 200)
    mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 100)
    MEL.connect_material_expressions(color, "", mul, "A")
    MEL.connect_material_expressions(glow, "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(mat)


def make_ghost():
    mat = new_material("M_Ghost", unreal.MaterialShadingModel.MSM_UNLIT, unreal.BlendMode.BLEND_TRANSLUCENT)
    color = vec_param(mat, "Color", (0.4, 0.9, 1.0, 1.0), -600, 0)
    opacity = scalar_param(mat, "Opacity", 0.35, -600, 200)
    MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    return finish(mat)


def make_art_set(solid, glow, ghost):
    path = f"{ART}/DA_Art"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    cls = unreal.load_class(None, "/Script/Bezi.BeziArtSet")
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    da = ATL.create_asset("DA_Art", ART, cls, factory)
    da.set_editor_property("cube", unreal.load_asset("/Engine/BasicShapes/Cube"))
    da.set_editor_property("sphere", unreal.load_asset("/Engine/BasicShapes/Sphere"))
    da.set_editor_property("cylinder", unreal.load_asset("/Engine/BasicShapes/Cylinder"))
    da.set_editor_property("cone", unreal.load_asset("/Engine/BasicShapes/Cone"))
    da.set_editor_property("plane", unreal.load_asset("/Engine/BasicShapes/Plane"))
    da.set_editor_property("solid", solid)
    da.set_editor_property("glow", glow)
    da.set_editor_property("ghost", ghost)
    da.set_editor_property("font", unreal.load_asset("/Engine/EngineFonts/Roboto"))
    sounds = {}
    for key in ["place", "run", "win", "fail", "portal", "flip", "click", "phase", "echo", "shrink", "music"]:
        p = f"/Game/Audio/S_{key}"
        if EAL.does_asset_exist(p):
            sounds[key] = unreal.load_asset(p)
    if sounds:
        da.set_editor_property("sounds", sounds)
    if EAL.does_asset_exist(f"{ART}/SM_Mascot"):
        da.set_editor_property("mascot_mesh", unreal.load_asset(f"{ART}/SM_Mascot"))
    icons = {}
    for key in ["arrow", "phase", "portal", "shrink", "echo"]:
        p = f"{ART}/UI/T_Icon_{key}"
        if EAL.does_asset_exist(p):
            icons[key] = unreal.load_asset(p)
    if icons:
        da.set_editor_property("icons", icons)
    thumbs = []
    i = 1
    while EAL.does_asset_exist(f"{ART}/UI/T_Thumb_{i:02d}"):
        thumbs.append(unreal.load_asset(f"{ART}/UI/T_Thumb_{i:02d}"))
        i += 1
    if thumbs:
        da.set_editor_property("level_thumbs", thumbs)
    log(f"DA_Art: {len(icons)} icons, {len(thumbs)} level thumbnails")
    if EAL.does_asset_exist(f"{ART}/T_Mascot"):
        da.set_editor_property("mascot", unreal.load_asset(f"{ART}/T_Mascot"))
    EAL.save_loaded_asset(da)
    log(f"DA_Art saved with {len(sounds)} sounds")


def make_map():
    path = "/Game/Maps/Workshop"
    if EAL.does_asset_exist(path):
        log("map exists, keeping it")
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.new_level(path)
    les.save_current_level()
    log("map created")


EAL.make_directory(ART)
s = make_solid()
g = make_glow()
h = make_ghost()
make_art_set(s, g, h)
make_map()
log("DONE")
