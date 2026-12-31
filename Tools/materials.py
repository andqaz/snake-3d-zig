"""Импортирует PBR-карты и собирает материалы статических и динамических сеток Snake."""

from pathlib import Path

import unreal as u

tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary


def texture(name):
    """Загружает карту из каталога генератора."""
    task = u.AssetImportTask()
    task.filename = str(
        Path(u.Paths.project_saved_dir()).resolve() / "Textures" / (name + ".png")
    )
    task.destination_path = "/Game"
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    tex = u.load_asset("/Game/" + name)
    if name.endswith("_N"):
        tex.set_editor_property(
            "compression_settings", u.TextureCompressionSettings.TC_NORMALMAP
        )
        tex.set_editor_property("srgb", False)
        u.EditorAssetLibrary.save_loaded_asset(tex)
    return tex


for suffix in ("", "_N"):
    if not u.EditorAssetLibrary.does_asset_exist("/Game/Dune" + suffix):
        texture("Dune" + suffix)
for name, rough in [
    ("Slate", 0.52),
    ("Scales", 0.31),
    ("Gloss", 0.19),
    ("Leaf", 0.43),
    ("Glow", 0.2),
    ("Dermis", 0.42),
    ("Chitin", 0.63),
    ("Hide", 0.79),
    ("Ophidian", 0.38),
]:
    if u.EditorAssetLibrary.does_asset_exist("/Game/M_" + name):
        continue
    m = tools.create_asset("M_" + name, "/Game", u.Material, u.MaterialFactoryNew())
    if not m:
        continue
    m.set_editor_property("two_sided", True)

    def node(kind, x, y, material=m):
        """Размещает узел в текущем графе."""
        return lib.create_material_expression(material, kind, x, y)

    color = node(u.MaterialExpressionVertexColor, -700, -300)
    if name in ["Slate", "Scales", "Dermis", "Chitin", "Hide", "Ophidian"]:
        blend = node(u.MaterialExpressionMultiply, -300, -200)
        lib.connect_material_expressions(color, "", blend, "A")
        for suffix in ["", "_N"]:
            sample = node(
                u.MaterialExpressionTextureSample, -700, 0 if not suffix else 440
            )
            sample.set_editor_property("texture", texture(name + suffix))
            if suffix:
                sample.set_editor_property(
                    "sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL
                )
                lib.connect_material_property(
                    sample, "RGB", u.MaterialProperty.MP_NORMAL
                )
            else:
                lib.connect_material_expressions(sample, "RGB", blend, "B")
        color = blend
    if name == "Glow":
        glow = node(u.MaterialExpressionMultiply, -300, -100)
        glow.set_editor_property("const_b", 12.0)
        lib.connect_material_expressions(color, "", glow, "A")
        lib.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    gloss = node(u.MaterialExpressionConstant, -250, 200)
    gloss.set_editor_property("r", rough)
    lib.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(gloss, "", u.MaterialProperty.MP_ROUGHNESS)

    u.EditorAssetLibrary.save_loaded_asset(m)
