"""Готовит материал кожи для TAA и TSR в редакторе Unreal.

Сохраняет исходные карты Ophidian. Каналы UV1 и UV2 из FSurface передают
смещение в предыдущий кадр только при расчёте скорости вершин.
"""

import unreal as u

lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
target = "/Game/M_MovingSkin"


def build():
    """Создаёт вариант материала и прерывает импорт при ошибке соединения узлов."""
    if assets.does_asset_exist(target):
        return
    mat = assets.duplicate_asset("/Game/M_Ophidian", target)
    if not mat:
        raise RuntimeError(target)

    def node(kind, x, y):
        return lib.create_material_expression(mat, kind, x, y)

    def link(src, dest, pin):
        if not lib.connect_material_expressions(src, "", dest, pin):
            raise RuntimeError(pin)

    xy = node(u.MaterialExpressionTextureCoordinate, -1200, 940)
    xy.set_editor_property("coordinate_index", 1)
    zw = node(u.MaterialExpressionTextureCoordinate, -1200, 1140)
    zw.set_editor_property("coordinate_index", 2)
    z = node(u.MaterialExpressionComponentMask, -990, 1140)
    z.set_editor_property("r", True)
    z.set_editor_property("g", False)
    link(zw, z, "")
    offset = node(u.MaterialExpressionAppendVector, -770, 970)
    link(xy, offset, "A")
    link(z, offset, "B")
    switch = node(u.MaterialExpressionPreviousFrameSwitch, -460, 810)
    link(node(u.MaterialExpressionConstant3Vector, -770, 720), switch, "Current Frame")
    link(offset, switch, "Previous Frame")
    if not lib.connect_material_property(
        switch, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    ):
        raise RuntimeError("WPO")
    lib.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError(target)
    u.log("Moving skin material saved")


build()
