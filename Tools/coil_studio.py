"""Сцена Blender для логотипа Snake. Освещает процедурную модель coil_mesh,
сохраняет редактируемую копию и рендерит кадры для Tools/title_snake.py.
"""

import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

tools = Path(__file__).resolve().parent
sys.path.insert(0, str(tools))
import coil_mesh as model

folder = tools.parent / "Saved" / "Hud" / "Studio"
folder.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
prefs = bpy.context.preferences.addons["cycles"].preferences
prefs.compute_device_type = "OPTIX"
devices = prefs.get_devices_for_type("OPTIX")
for device in devices:
    device.use = device.type == "OPTIX"
if any(d.use for d in devices):
    scene.cycles.device = "GPU"
scene.cycles.samples = 12
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.use_persistent_data = True
scene.render.film_transparent = True
scene.render.resolution_x = scene.render.resolution_y = 768
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
scene.world = bpy.data.worlds.new("Sky")
scene.world.color = (0.32, 0.39, 0.46)
bpy.ops.object.camera_add(location=(128, -128, 500))
scene.camera = bpy.context.object
scene.camera.data.type = "ORTHO"
scene.camera.data.ortho_scale = 256
scene.camera.data.clip_end = 900
for pos, power, size, tint in [
    ((19, -18, 245), 980000, 175, (1, 0.95, 0.78)),
    ((145, 94, 5), 1120000, 120, (0.78, 1, 0.85)),
    ((298, -235, 140), 360000, 135, (0.65, 0.85, 1)),
]:
    bpy.ops.object.light_add(type="AREA", location=pos)
    lamp = bpy.context.object
    lamp.rotation_euler = (
        (Vector((128, -128, 0)) - lamp.location).to_track_quat("-Z", "Y").to_euler()
    )
    lamp.data.energy = power
    lamp.data.size = size
    lamp.data.color = tint

for name, rgb in {
    "Pine": "06382f",
    "Jade": "26a960",
    "Leaf": "87cb3e",
    "Mint": "caf671",
    "Lime": "aacc39",
    "Honey": "ffe396",
    "Ruby": "c51342",
    "Ink": "110c13",
    "Gold": "ff9912",
    "Sun": "ffb513",
    "White": "ffffff",
}.items():
    mat = bpy.data.materials.new(name)
    shader = mat.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = tuple(
        (n / 255) ** 2.2 for n in bytes.fromhex(rgb)
    ) + (1,)
    shader.inputs["Roughness"].default_value = 0.18 if name in ("Ink", "Gold") else 0.39
    if name == "White":
        shader.inputs["Emission Strength"].default_value = 3
        shader.inputs["Emission Color"].default_value = (1, 1, 1, 1)

bpy.ops.object.empty_add()
head = bpy.context.object
head.name = "Skull pivot"


def mesh(name, xyz, faces, colors, parent=None):
    """Создаёт сетку в координатах камеры или обновляет деформацию без смены топологии."""
    xyz = xyz * (1, -1, 1)
    obj = bpy.data.objects.get(name)
    if obj:
        obj.data.vertices.foreach_set("co", xyz.astype("f").ravel())
        obj.data.update()
        return
    data = bpy.data.meshes.new(name)
    data.from_pydata(xyz, [], faces)
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    obj.parent = parent
    slots = list(dict.fromkeys(colors))
    for key in slots:
        data.materials.append(bpy.data.materials[key])
    data.polygons.foreach_set(
        "material_index", np.array([slots.index(key) for key in colors], dtype="i")
    )
    data.polygons.foreach_set("use_smooth", np.ones(len(faces), bool))


def detail(pos, radii, color, angle=0):
    """Создаёт и возвращает парные детали морды в локальных координатах головы."""
    pair = []
    x, y, z = pos
    for sign in (1, -1):
        bpy.ops.mesh.primitive_uv_sphere_add(
            segments=48, ring_count=24, location=(x, -y, sign * z)
        )
        obj = bpy.context.object
        obj.parent = head
        obj.scale = radii
        obj.rotation_euler.z = angle
        obj.data.materials.append(bpy.data.materials[color])
        bpy.ops.object.shade_smooth()
        pair.append(obj)
    return pair


for part in model.skull():
    mesh(*part, head)
detail((31, -6, 19), (10.8, 10.8, 4.6), "Pine")
detail((31, -6, 20), (9.7, 9.7, 4.85), "Ink")
detail((31, -6, 21), (8.4, 8.4, 4.6), "Gold")
detail((31, -5, 22), (7.4, 6.9, 3.9), "Sun")
pupils = detail((32, -6, 24), (3.7, 8, 2.65), "Ink", 0.28)
detail((29, -10, 26.3), (2.05, 2.05, 0.95), "White")
detail((35, -3, 26), (0.85, 0.85, 0.6), "White")
detail((55, -3, 12), (2.9, 1.75, 1.6), "Pine", 0.65)
detail((55, -3, 12.8), (2.2, 1.26, 1.25), "Ink", 0.65)


def pose(frame):
    """Синхронизирует поворот головы и изменение позвоночника по фазе цикла."""
    phase = math.tau * frame / 64
    path, forward = model.backbone(phase)
    head.location = (path[-1, 0], -path[-1, 1], 0)
    head.rotation_euler.z = -math.atan2(*forward[-1, ::-1])
    # Небольшой поворот зрачков при движении морды.
    for pupil in pupils:
        pupil.location.x = 32 + 1.3 * math.sin(phase + 0.3)
    for part in model.body(path, forward):
        mesh(*part)
    for part in model.tongue(phase):
        mesh(*part, head)
    scene.render.filepath = str(folder / f"{frame:02}.png")


pose(0)
if "--save-model" in sys.argv:
    source = tools.parent / "Art"
    source.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(source / "TitleSnake.blend"))
for frame in range(64 if "--all" in sys.argv else 1):
    if frame:
        pose(frame)
    bpy.ops.render.render(write_still=True)
