"""Собирает в Unreal материал небосвода для отражений на мокром поле.

Умножает цвет процедурных облаков на освещённость из FDaylight.
"""

import unreal as u


def build():
    """Создаёт материал с параметром SkyLight и проверяет все связи перед сохранением."""
    assets = u.EditorAssetLibrary
    path = "/Game/M_DaySky"
    if assets.does_asset_exist(path):
        return
    mat = assets.duplicate_asset("/Game/M_Cloud", path)
    lib = u.MaterialEditingLibrary
    prop = u.MaterialProperty.MP_EMISSIVE_COLOR
    clouds = lib.get_material_property_input_node(mat, prop)
    tint = lib.create_material_expression(
        mat, u.MaterialExpressionVectorParameter, -640, 230
    )
    tint.set_editor_property("parameter_name", "SkyLight")
    tint.set_editor_property("default_value", u.LinearColor(1, 1, 1, 1))
    mix = lib.create_material_expression(mat, u.MaterialExpressionMultiply, -170, 100)
    for node, pin in ((clouds, "A"), (tint, "B")):
        if not lib.connect_material_expressions(node, "", mix, pin):
            raise RuntimeError(pin)
    if not lib.connect_material_property(mix, "", prop):
        raise RuntimeError("SkyLight")
    lib.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError(path)
    u.log("Day sky material saved")


build()
