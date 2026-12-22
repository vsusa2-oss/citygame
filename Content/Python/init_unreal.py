"""Runs when the Unreal editor opens. Creates the two shared materials if the project does not have them yet."""
import unreal

FOLDER = "/Game/Materials"
PINS = unreal.MaterialProperty


def make_material(name, glass):
    if unreal.EditorAssetLibrary.does_asset_exist(f"{FOLDER}/{name}"):
        return
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    edit = unreal.MaterialEditingLibrary
    edit.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def parameter(kind, title, default, y):
        node = edit.create_material_expression(material, kind, -500, y)
        node.set_editor_property("parameter_name", title)
        node.set_editor_property("default_value", default)
        return node

    def scalar(title, default, y):
        return parameter(unreal.MaterialExpressionScalarParameter, title, default, y)

    color = parameter(unreal.MaterialExpressionVectorParameter, "Color", unreal.LinearColor(0.5, 0.5, 0.5, 1), 0)
    edit.connect_material_property(color, "", PINS.MP_BASE_COLOR)
    edit.connect_material_property(scalar("Metallic", 0.0, 200), "", PINS.MP_METALLIC)
    edit.connect_material_property(scalar("Roughness", 0.5, 300), "", PINS.MP_ROUGHNESS)

    if glass:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("two_sided", True)
        edit.connect_material_property(scalar("Opacity", 0.18, 400), "", PINS.MP_OPACITY)
    else:
        glow = edit.create_material_expression(material, unreal.MaterialExpressionMultiply, -200, 450)
        edit.connect_material_expressions(color, "", glow, "A")
        edit.connect_material_expressions(scalar("Glow", 0.0, 500), "", glow, "B")
        edit.connect_material_property(glow, "", PINS.MP_EMISSIVE_COLOR)

    edit.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)


make_material("M_Surface", glass=False)
make_material("M_Glass", glass=True)
