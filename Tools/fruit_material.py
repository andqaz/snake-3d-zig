"""Собирает материал кожуры Unreal из Fruit.hlsl для процедурных мешей плодов.
UV1 и UV2 заполняет Fruits::Upload. Материалы остальных объектов не изменяются.
"""

from pathlib import Path

import unreal as u

lib = u.MaterialEditingLibrary
path = "/Game/M_Fruit"
if u.EditorAssetLibrary.does_asset_exist(path):
    material = u.load_asset(path)
    lib.delete_all_material_expressions(material)
else:
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Fruit", "/Game", u.Material, u.MaterialFactoryNew()
    )
material.set_editor_property("two_sided", True)


def node(kind, x, y):
    """Добавляет узел графа материала кожуры."""
    return lib.create_material_expression(material, kind, x, y)


custom = node(u.MaterialExpressionCustom, -500, 0)
custom.set_editor_property(
    "code",
    (Path(u.Paths.project_dir()) / "Tools/Fruit.hlsl").read_text(encoding="utf8"),
)
custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
slots = []
sources = {}
for index, key in enumerate(("Pigment", "LocalXY", "HeightFinish")):
    if index:
        source = node(u.MaterialExpressionTextureCoordinate, -900, index * 180)
        source.set_editor_property("coordinate_index", index)
    else:
        source = node(u.MaterialExpressionVertexColor, -900, -180)
    pin = u.CustomInput()
    pin.set_editor_property("input_name", key)
    slots.append(pin)
    sources[key] = source
custom.set_editor_property("inputs", slots)
for key, source in sources.items():
    assert lib.connect_material_expressions(source, "", custom, key)
for channels, prop in (
    ("rgb", u.MaterialProperty.MP_BASE_COLOR),
    ("a", u.MaterialProperty.MP_ROUGHNESS),
):
    mask = node(
        u.MaterialExpressionComponentMask, -240, 0 if channels == "rgb" else 200
    )
    for channel in "rgba":
        mask.set_editor_property(channel, channel in channels)
    assert lib.connect_material_expressions(custom, "", mask, "")
    assert lib.connect_material_property(mask, "", prop)
u.EditorAssetLibrary.save_loaded_asset(material)
