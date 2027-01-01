"""Строит граф мокрого камня и материалы капель и облачного неба в редакторе Unreal."""

from pathlib import Path

import unreal as u

lib = u.MaterialEditingLibrary
prop = u.MaterialProperty
root = Path(u.Paths.project_dir()).resolve()


def material(name):
    """Обновляет только погодные материалы проекта."""
    path = "/Game/" + name
    if u.EditorAssetLibrary.does_asset_exist(path):
        result = u.load_asset(path)
        lib.delete_all_material_expressions(result)
    else:
        result = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, "/Game", u.Material, u.MaterialFactoryNew()
        )
    result.set_editor_property("two_sided", True)
    return result


def node(kind, x, y):
    """Добавляет выражение к активному материалу."""
    return lib.create_material_expression(
        m, getattr(u, "MaterialExpression" + kind), x, y
    )


def link(a, b, label, pin=""):
    """Проверяет соединение контактов графа."""
    assert lib.connect_material_expressions(a, pin, b, label), label


def mask(src, channels, x, y):
    """Выделяет каналы результата HLSL."""
    out = node("ComponentMask", x, y)
    for c in "rgba":
        out.set_editor_property(c, c in channels)
    link(src, out, "")
    return out


def scalar(name, y):
    """Параметр экземпляра материала, который обновляет симуляция."""
    param = node("ScalarParameter", -1150, y)
    param.set_editor_property("parameter_name", name)
    return param


def sample(name, y):
    """Загружает цвет или нормали сланца."""
    tex = node("TextureSample", -1530, y)
    tex.set_editor_property("texture", u.load_asset("/Game/" + name))
    if name.endswith("_N"):
        tex.set_editor_property(
            "sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL
        )
    return tex


for surface, texture in (("M_Rainstone", "Slate"), ("M_Dune", "Dune")):
    m = material(surface)
    vertex = node("VertexColor", -1050, -650)
    slate = sample(texture, -600)
    normal = sample(texture + "_N", -290)
    pos = node("WorldPosition", -1800, 350)
    coords = node("Multiply", -1540, 370)
    coords.set_editor_property("const_b", 0.0036)
    link(mask(pos, "rg", -1730, 370), coords, "A")
    basin = sample("Slate", 570)
    link(coords, basin, "UVs")
    custom = node("Custom", -800, 0)
    custom.set_editor_property(
        "code",
        (root / "Tools/Rain.hlsl")
        .read_text(encoding="utf8")
        .replace(".52,lerp", ".84,lerp")
        if texture == "Dune"
        else (root / "Tools/Rain.hlsl").read_text(encoding="utf8"),
    )
    custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    slots = []
    inputs = {}
    for prefix, y in (("", 530), ("Extra", 1020)):
        contact = node("VectorParameter", -1150, y)
        contact.set_editor_property("parameter_name", prefix + "FruitContact")
        contact.set_editor_property("default_value", u.LinearColor(0, 0, 0, 0))
        projection = node("VectorParameter", -1150, y + 230)
        projection.set_editor_property("parameter_name", prefix + "FruitProjection")
        projection.set_editor_property("default_value", u.LinearColor(0, 0, 0, 0))
        inputs[prefix + "CastShape"] = (projection, "")
        inputs[prefix + "CastOpacity"] = (projection, "A")
        inputs[prefix + "FruitFootprint"] = (contact, "")
        inputs[prefix + "FruitOpacity"] = (contact, "A")
    inputs.update({
        "PositionWS": (pos, ""),
        "StoneN": (normal, "RGB"),
        "Basin": (basin, "R"),
        "Wetness": (scalar("Wetness", -95), ""),
        "RainTime": (scalar("RainTime", 105), ""),
        "Rain": (scalar("Rain", 310), ""),
    })
    for name in inputs:
        item = u.CustomInput()
        item.set_editor_property("input_name", name)
        slots.append(item)
    custom.set_editor_property("inputs", slots)
    for name, (src, pin) in inputs.items():
        link(src, custom, name, pin)
    tint = node("Multiply", -750, -480)
    link(slate, tint, "A", "RGB")
    link(vertex, tint, "B")
    base = node("Multiply", -290, -400)
    # Карта сока хранит цвет и плотность в мировых координатах игрового поля.
    juice = node("TextureObjectParameter", -1200, 1070)
    juice.set_editor_property("parameter_name", "JuiceMap")
    juice.set_editor_property("texture", u.load_asset("/Game/Slate"))
    mix = node("Custom", -480, -620)
    mix.set_editor_property("code", (root / "Tools/Juice.hlsl").read_text(encoding="utf8"))
    mix.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    layers = {
        "Field": (juice, ""),
        "Active": (scalar("JuiceActive", 1280), ""),
        "GroundTint": (tint, ""),
        "PositionWS": (pos, ""),
        "Finish": (custom, ""),
        "Water": (inputs["Wetness"][0], ""),
        "Grain": (basin, "R"),
    }
    pins = []
    for name in layers:
        item = u.CustomInput()
        item.set_editor_property("input_name", name)
        pins.append(item)
    mix.set_editor_property("inputs", pins)
    for name, (src, pin) in layers.items():
        link(src, mix, name, pin)
    link(mask(mix, "rgb", -380, -500), base, "A")
    link(mask(custom, "a", -540, -230), base, "B")
    n = node("DeriveNormalZ", -250, 165)
    link(mask(custom, "rg", -470, 190), n, "")
    lib.connect_material_property(n, "", prop.MP_NORMAL)
    lib.connect_material_property(base, "", prop.MP_BASE_COLOR)
    lib.connect_material_property(mask(mix, "a", -390, 0), "", prop.MP_ROUGHNESS)
    u.EditorAssetLibrary.save_loaded_asset(m)
for name in (
    ()
    if "-GroundOnly" in u.SystemLibrary.get_command_line()
    else ("M_Drizzle", "M_Cloud")
):
    m = material(name)
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    v = node("VertexColor", -300, 0)
    if name == "M_Drizzle":
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        lib.connect_material_property(v, "A", prop.MP_OPACITY)
    lib.connect_material_property(v, "", prop.MP_EMISSIVE_COLOR)
    u.EditorAssetLibrary.save_loaded_asset(m)
