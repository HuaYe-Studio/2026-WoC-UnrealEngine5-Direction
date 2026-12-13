"""Give the supplied FBX head its own slot without changing skin or animation."""
import argparse
from pathlib import Path
import sys
import types

parser = argparse.ArgumentParser()
parser.add_argument("source", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--idle-reference", action="store_true")
parser.add_argument("--blender-fbx", type=Path, default=Path(
    "C:/Program Files/Blender Foundation/Blender 5.0/5.0/scripts/addons_core/io_scene_fbx"))
args = parser.parse_args()

package = types.ModuleType("fbx")
package.__path__ = [str(args.blender_fbx)]
sys.modules["fbx"] = package
from fbx import encode_bin, parse_fbx


def child(node, tag):
    return next(element for element in node.elems if element.id == tag)


def name(element):
    return element.props[1].split(b"\x00")[0]


property_methods = dict(zip(
    b"BCZYILFDRSilfdbc",
    ("bool", "char", "int8", "int16", "int32", "int64", "float32", "float64", "bytes",
     "string", "int32_array", "int64_array", "float32_array", "float64_array", "bool_array", "byte_array"),
))


def encode(element):
    result = encode_bin.FBXElem(element.id)
    for kind, value in zip(element.props_type, element.props, strict=True):
        getattr(result, "add_" + property_methods[kind])(value)
    result.elems.extend(encode(item) for item in element.elems)
    return result


root, version = parse_fbx.parse(str(args.source))
objects = child(root, b"Objects")
connections = child(root, b"Connections")
head = next(item for item in objects.elems if item.id == b"Model" and name(item) == b"Metro_Goblin_Head")
body = next(item for item in objects.elems if item.id == b"Material" and name(item) == b"MAT_Monster_Goblin")
old_link = [b"OO", body.props[0], head.props[0]]
link, = (item for item in connections.elems if item.props == old_link)
new_id = max(item.props[0] for item in objects.elems) + 1
new_name = b"MAT_Metro_Goblin_Head"
assert all(item.id != b"Material" or name(item) != new_name for item in objects.elems)
material_props = body.props.copy()
material_props[0] = new_id
material_props[1] = new_name + b"\x00\x01Material"
objects.elems.append(body._replace(props=material_props))
link.props[1] = new_id

definitions = child(root, b"Definitions")
child(definitions, b"Count").props[0] += 1
material_type = next(item for item in definitions.elems if item.props == [b"Material"])
child(material_type, b"Count").props[0] += 1

if args.idle_reference:
    from collections import Counter

    idle_name = b"Goblin_Ani_Idle"
    removed = {item.props[0] for item in objects.elems
               if item.id == b"AnimationStack" and name(item) != idle_name}
    for _ in range(3):
        removed.update({item.props[1] for item in connections.elems
                        if item.props[2] in removed})
    counts = Counter(item.id for item in objects.elems if item.props[0] in removed)
    objects.elems[:] = [item for item in objects.elems if item.props[0] not in removed]
    connections.elems[:] = [item for item in connections.elems
                            if not removed.intersection(item.props[1:3])]
    child(definitions, b"Count").props[0] -= sum(counts.values())
    for item in definitions.elems:
        if item.id == b"ObjectType":
            child(item, b"Count").props[0] -= counts[item.props[0]]
    takes = child(root, b"Takes")
    takes.elems[:] = [item for item in takes.elems if item.id == b"Current" or item.props[0] == idle_name]
    child(takes, b"Current").props[0] = idle_name

args.output.parent.mkdir(parents=True, exist_ok=True)
with encode_bin.FBXElem.enable_multithreading_cm():
    output = encode(root)
encode_bin.write(str(args.output), output, version)

# Confirm every non-material object, including mesh, skin and animation, survived the round trip.
checked, checked_version = parse_fbx.parse(str(args.output))
assert checked_version == version
assert child(checked, b"Objects") == objects
assert child(checked, b"Connections") == connections
