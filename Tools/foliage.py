"""Создаёт материал ветра для растений Snake. UV0 хранит изгиб и фазу, UV1 хранит смещение по высоте."""

import unreal as u

lib = u.MaterialEditingLibrary
material = u.load_asset("/Game/M_Foliage") if u.EditorAssetLibrary.does_asset_exist("/Game/M_Foliage") else u.AssetToolsHelpers.get_asset_tools().create_asset(
    "M_Foliage", "/Game", u.Material, u.MaterialFactoryNew()
)
lib.delete_all_material_expressions(material)
material.set_editor_property("two_sided", True)


def node(kind, x, y):
    """Добавляет узел в граф ветра."""
    return lib.create_material_expression(material, kind, x, y)


color = node(u.MaterialExpressionVertexColor, -450, -240)
rough = node(u.MaterialExpressionConstant, -450, -90)
rough.set_editor_property("r", 0.43)
assert lib.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
assert lib.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
gust = node(u.MaterialExpressionCustom, -350, 260)
gust.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
gust.set_editor_property("code", """
float p = ClockWind * 1.8 + LeafData.y;
return float3(3*sin(p), 4*cos(p*.73), 2.7*sin(p + ZPhase.x))*LeafData.x*Strength;
""")
inputs = {}
for index, key in enumerate(("LeafData", "ZPhase", "ClockWind", "Strength")):
    if index < 2:
        param = node(u.MaterialExpressionTextureCoordinate, -720, 160 + index * 130)
        param.set_editor_property("coordinate_index", index)
    else:
        param = node(u.MaterialExpressionScalarParameter, -720, 160 + index * 130)
        param.set_editor_property("parameter_name", key)
    inputs[key] = param
slots = []
for key in inputs:
    slot = u.CustomInput()
    slot.set_editor_property("input_name", key)
    slots.append(slot)
gust.set_editor_property("inputs", slots)
for key, source in inputs.items():
    assert lib.connect_material_expressions(source, "", gust, key)
assert lib.connect_material_property(gust, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
lib.recompile_material(material)
u.EditorAssetLibrary.save_loaded_asset(material)

