"""Validate the SPIR-V byte arrays actually shipped by the Vulkan backend."""

from pathlib import Path
import re
import subprocess
import tempfile


SHADERS = Path(__file__).resolve().parents[2] / "src/rhi/shaders_gen"
STAGES = ("ui_vs", "ui_ps", "fullscreen_vs", "blur_down_ps", "blur_up_ps")


def check_shared_layout(binary, types):
    assembly = subprocess.check_output(["spirv-dis", "--raw-id", str(binary)], text=True)
    header = (SHADERS.parents[2] / "include/gran/render/gpu_types.hpp").read_text(encoding="utf-8")
    names = {name: identifier for identifier, name in re.findall(r'OpName (%\d+) "([^"]+)"', assembly)}
    for name in types:
        expected = {member: int(offset) for member, offset in
                    re.findall(rf"offsetof\({name}, (\w+)\) == (\d+)", header)}
        symbol = "type.ConstantBuffer.FrameConstants" if name == "FrameConstants" else name
        identifier = names[symbol]
        members = dict(re.findall(rf'OpMemberName {identifier} (\d+) "(\w+)"', assembly))
        offsets = re.findall(rf"OpMemberDecorate {identifier} (\d+) Offset (\d+)", assembly)
        if not expected or {members[index]: int(offset) for index, offset in offsets} != expected:
            raise ValueError(f"{binary.name}: {name} member offsets differ from gpu_types.hpp")
        if name != "FrameConstants":
            size = re.search(rf"sizeof\({name}\) == (\d+)", header)[1]
            arrays = re.findall(rf"(%\d+) = OpTypeRuntimeArray {identifier}\b", assembly)
            if not arrays or any(not re.search(rf"OpDecorate {array} ArrayStride {size}\b", assembly) for array in arrays):
                raise ValueError(f"{binary.name}: {name} array stride differs from sizeof")


def validate(stage, directory):
    source = (SHADERS / f"{stage}_spv.cpp").read_text(encoding="utf-8")
    definition = re.search(rf"const unsigned char {stage.upper()}_SPV\[\] = \{{([^}}]+)\}};", source)
    if definition is None:
        raise ValueError(f"{stage}: missing embedded bytecode")
    values = definition[1].strip().rstrip(",").split(",")
    binary = directory / f"{stage}.spv"
    stored = bytes(int(value.strip(), 16) for value in values)
    length = re.search(rf"const std::size_t {stage.upper()}_SPV_SIZE = (\d+);", source)
    if length is None or int(length[1]) + 1 != len(stored) or stored[-1] != 0:
        raise ValueError(f"{stage}: invalid gran_embed size or terminator")
    binary.write_bytes(stored[:-1])
    subprocess.run(["spirv-val", "--target-env", "vulkan1.0", str(binary)], check=True)
    if stage == "ui_vs":
        check_shared_layout(binary, ("GpuInstance", "FrameConstants"))
    if stage == "ui_ps":
        check_shared_layout(binary, ("GpuInstance", "GpuClip", "FrameConstants"))
    print(f"{stage}: validated {binary.stat().st_size} embedded SPIR-V bytes")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temporary:
        for shader in STAGES:
            validate(shader, Path(temporary))
