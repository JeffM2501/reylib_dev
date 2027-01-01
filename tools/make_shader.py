"""Compiles a custom shader for reylib.

    python tools/make_shader.py glow.hlsl glow.rlshader    a file, for rlLoadShader
    python tools/make_shader.py glow.hlsl glow.h           a C header with an RLShaderData called GlowShader

include/reylib_shader.hlsl says how to write one.

Needs a DirectXShaderCompiler (dxc) that can write SPIR-V. The one in the Vulkan SDK and the Microsoft.Direct3D.DXC NuGet
package both can, the one in the Windows SDK can not. It is found in the PATH, the Vulkan SDK or the NuGet packages of
the user. Otherwise use --dxc PATH, or set DXC to its path.

For Metal, which is what macOS uses, it also needs SPIRV-Cross. That is part of the Vulkan SDK and of RenderDoc for Windows, and
is found in the same way. Otherwise use --spirv-cross PATH, or set SPIRV_CROSS to its path. Without it the result only
works with Direct3D 12 and Vulkan.
"""

import argparse
import concurrent.futures
import os
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile

INCLUDE_DIR = pathlib.Path(__file__).resolve().parent.parent / "include"

# All of these have to be the same as in reylib_shaders.h
VERSION = 1
NAME_SIZE = 32
MAX_VALUES_SIZE = 4096
MAX_TEXTURES = 7
DXIL, SPIRV, MSL = 0, 1, 2
FLOAT, INT = 0, 1

# In the order of RLShaderStage
STAGES = [
    ("RLBatchEntry", "vs_6_0", ["-D", "RL_VERTEX_STAGE"]),
    ("RLMeshEntry", "vs_6_0", ["-D", "RL_VERTEX_STAGE"]),
    ("RLBoneMeshEntry", "vs_6_0", ["-D", "RL_VERTEX_STAGE"]),
    ("RLPixelEntry", "ps_6_0", []),
]
PIXEL_STAGE = 3


def fail(message):
    sys.exit(f"error: {message}")


def find_dxc(path):
    if path:
        return path
    if os.environ.get("DXC"):
        return os.environ["DXC"]

    name = "dxc.exe" if os.name == "nt" else "dxc"
    sdk = os.environ.get("VULKAN_SDK")
    if sdk:
        for folder in ("Bin", "bin"):
            if (pathlib.Path(sdk) / folder / name).is_file():
                return str(pathlib.Path(sdk) / folder / name)

    packages = pathlib.Path.home() / ".nuget" / "packages" / "microsoft.direct3d.dxc"
    found = list(packages.glob("*/build/native/bin/x64/dxc.exe")) if os.name == "nt" else []
    if found:
        return str(max(found, key=lambda file: [int(part) for part in re.findall(r"\d+", file.relative_to(packages).parts[0])]))

    return shutil.which("dxc") or fail("dxc was not found, use --dxc PATH")


def find_spirv_cross(path):
    """Returns None if there is none."""
    path = path or os.environ.get("SPIRV_CROSS")
    if path:
        return path

    name = "spirv-cross.exe" if os.name == "nt" else "spirv-cross"
    places = []
    if os.environ.get("VULKAN_SDK"):
        places += [pathlib.Path(os.environ["VULKAN_SDK"]) / folder / name for folder in ("Bin", "bin")]
    if os.environ.get("ProgramFiles"):
        places.append(pathlib.Path(os.environ["ProgramFiles"]) / "RenderDoc" / "plugins" / "spirv" / name)
    return next((str(place) for place in places if place.is_file()), None) or shutil.which("spirv-cross")


def translate_to_metal(spirv_cross, source, spirv, entry, has_values):
    # Metal has one list of numbers for all buffers. SDL wants those with values first, and then the one with the bones.
    words = list(struct.unpack(f"<{len(spirv) // 4}I", spirv))
    bones = {variable for space, variable in Reflection(spirv).spaces() if space == 0}
    position = 5
    while position < len(words):
        if words[position] & 0xffff == 71 and words[position + 1] in bones and words[position + 2] == 33:
            words[position + 3] = 2 if has_values else 1
        position += words[position] >> 16

    with tempfile.TemporaryDirectory() as folder:
        file, out = pathlib.Path(folder) / "shader.spv", pathlib.Path(folder) / "shader.metal"
        file.write_bytes(struct.pack(f"<{len(words)}I", *words))
        command = [spirv_cross, str(file), "--msl", "--msl-version", "20100", "--msl-decoration-binding", "--output", str(out)]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        text = out.read_text(encoding="utf-8") if result.returncode == 0 and out.is_file() else ""
    if not re.search(rf"\b(vertex|fragment) \w+ {entry}\(", text):
        fail(f"{source} can not be translated to Metal: {(result.stdout + result.stderr).strip()}")
    return text.encode() + b"\0"     # SDL needs the end


def compile_stage(dxc, source, entry, profile, extra):
    with tempfile.TemporaryDirectory() as folder:
        out = pathlib.Path(folder) / "shader.bin"
        command = [dxc, "-nologo", "-O3", "-T", profile, "-E", entry, "-I", str(INCLUDE_DIR), *extra, "-Fo", str(out), str(source)]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        messages = (result.stdout + result.stderr).strip()
        if messages:
            print(messages, file=sys.stderr)
        if result.returncode != 0 or not out.is_file():
            fail(f"{source} does not compile")
        return out.read_bytes()


class Reflection:
    """What a SPIR-V shader uses. Only reads the few instructions that say so."""

    def __init__(self, code):
        words = struct.unpack(f"<{len(code) // 4}I", code)
        self.names, self.member_names, self.decorations, self.member_decorations = {}, {}, {}, {}
        self.types, self.constants, self.variables = {}, {}, []

        position = 5
        while position < len(words):
            count, op = words[position] >> 16, words[position] & 0xffff
            args = words[position + 1:position + count]
            position += count
            if op == 5:
                self.names[args[0]] = self.text(args[1:])
            elif op == 6:
                self.member_names[args[0], args[1]] = self.text(args[2:])
            elif op == 71:
                self.decorations[args[0], args[1]] = args[2:]
            elif op == 72:
                self.member_decorations[args[0], args[1], args[2]] = args[3:]
            elif 19 <= op <= 32:
                self.types[args[0]] = (op, args[1:])
            elif op == 43:
                self.constants[args[1]] = args[2]
            elif op == 59:
                self.variables.append((args[1], args[0]))

    @staticmethod
    def text(words):
        return struct.pack(f"<{len(words)}I", *words).split(b"\0")[0].decode()

    def resources(self):
        """The set, binding, name and type of everything that has a binding."""
        for variable, pointer in self.variables:
            if (variable, 33) in self.decorations:
                space = self.decorations.get((variable, 34), (0,))[0]
                yield space, self.decorations[variable, 33][0], self.names.get(variable, ""), self.types[pointer][1][1]

    def spaces(self):
        """The set and the id of everything that has one."""
        return [(self.decorations[variable, 34][0], variable) for variable, _ in self.variables if (variable, 34) in self.decorations]

    def value(self, struct_type, index, type_id):
        name = self.member_names[struct_type, index]
        offset = self.member_decorations[struct_type, index, 35][0]
        count, components = 1, 1

        op, args = self.types[type_id]
        if op == 28:
            count = self.constants[args[1]]
            op, args = self.types[args[0]]
        if op == 24:
            if args[1] != 4 or self.types[args[0]][1][1] != 4:
                fail(f"{name}: the only matrix that can be used is float4x4")
            if (struct_type, index, 5) in self.member_decorations:
                fail(f"{name}: row_major can not be used")
            components = 16
            op, args = self.types[self.types[args[0]][1][0]]
        elif op == 23:
            components = args[1]
            op, args = self.types[args[0]]

        if op not in (21, 22) or args[0] != 32:
            fail(f"{name}: values can only be float, int, uint, bool, vectors of these, float4x4, and arrays")
        return name, FLOAT if op == 22 else INT, components, count, offset

    def values(self):
        for space, binding, _, type_id in self.resources():
            if space == 3 and binding == 1:
                return [self.value(type_id, index, member) for index, member in enumerate(self.types[type_id][1])]
        return []

    def textures(self):
        # A sampler has the number of its texture, and is found with it
        return sorted((name, binding) for space, binding, name, type_id in self.resources()
                      if space == 2 and name != "rlTexture" and self.types[type_id][0] != 26)


def value_end(value):
    _, _, components, count, offset = value
    return offset + (count - 1) * (64 if components == 16 else 16) + components * 4


def check_names(items):
    for name in items:
        if len(name.encode()) >= NAME_SIZE:
            fail(f"{name}: names can have up to {NAME_SIZE - 1} characters")


def make_shader(dxc, spirv_cross, source):
    text = re.sub(r"//[^\n]*|/\*.*?\*/", " ", source.read_text(encoding="utf-8-sig"), flags=re.S)
    if not re.search(r"\bfloat4\s+PixelMain\s*\(", text):
        fail(f"{source} has no float4 PixelMain(RLPixel pixel)")

    # The compiler only has confusing messages for these
    numbers = {}
    for name, number in re.findall(r"\bRL_TEXTURE\s*\(\s*(\w+)\s*,\s*(\d+)\s*\)", text):
        if not 1 <= int(number) <= MAX_TEXTURES:
            fail(f"{name}: textures have numbers from 1 to {MAX_TEXTURES}")
        if int(number) in numbers:
            fail(f"{name}: {numbers[int(number)]} already has the number {number}")
        numbers[int(number)] = name

    has_vertex_main = ["-D", "RL_HAS_VERTEX_MAIN"] if re.search(r"\bvoid\s+VertexMain\s*\(", text) else []

    # This also finds what is declared but not used. Names are then never missing just because something is switched off.
    pixel = STAGES[PIXEL_STAGE]
    keep_all = ["-spirv", "-fspv-preserve-bindings"]
    reflection = Reflection(compile_stage(dxc, source, *pixel[:2], keep_all))   # Alone, so that errors are only shown once
    values, textures = reflection.values(), reflection.textures()

    # Direct3D and Vulkan do not always put the values at the same places
    packed = Reflection(compile_stage(dxc, source, *pixel[:2], keep_all + ["-fvk-use-dx-layout"])).values()
    for value, other in zip(values, packed):
        if value != other:
            fail(f"{value[0]}: this is at different places in Direct3D and Vulkan. Put arrays last, and in front of them the larger values first.")

    check_names([value[0] for value in values] + [name for name, _ in textures])
    size = (max(map(value_end, values), default=0) + 15) // 16 * 16
    if size > MAX_VALUES_SIZE:
        fail(f"the values need {size} bytes, there is only room for {MAX_VALUES_SIZE}")

    def compile_format(job):
        stage, format_ = job
        entry, profile, defines = STAGES[stage]
        extra = defines + (has_vertex_main if stage != PIXEL_STAGE else []) + (["-spirv"] if format_ == SPIRV else [])
        return compile_stage(dxc, source, entry, profile, extra)

    jobs = [(stage, format_) for stage in range(len(STAGES)) for format_ in (DXIL, SPIRV)]
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        compiled = dict(zip(jobs, pool.map(compile_format, jobs)))

    for stage in range(len(STAGES)):
        allowed = (2, 3) if stage == PIXEL_STAGE else (0, 1)
        for space, binding, name, _ in Reflection(compiled[stage, SPIRV]).resources():
            if space not in allowed:
                fail(f"VertexMain can not use {name or 'textures or lights'}, only PixelMain can")
            if space in (1, 3) and binding > 1 or space == 0 and binding > 0:
                fail(f"{name}: use RL_VALUES and RL_TEXTURE, a shader can not have other buffers")

    if spirv_cross:
        for stage, (entry, _, _) in enumerate(STAGES):
            compiled[stage, MSL] = translate_to_metal(spirv_cross, source, compiled[stage, SPIRV], entry, size > 0)
    else:
        print("warning: SPIRV-Cross was not found, so this will not work with Metal on macOS. Use --spirv-cross PATH", file=sys.stderr)

    codes = [(format_, stage, code + b"\0" * (-len(code) % 4)) for (stage, format_), code in compiled.items()]
    return size, values, textures, codes


def write_file(output, shader):
    size, values, textures, codes = shader
    body = struct.pack("<4I", size, len(values), len(textures), len(codes))
    for name, type_, components, count, offset in values:
        body += struct.pack(f"<{NAME_SIZE}s4I", name.encode(), type_, components, count, offset)
    for name, number in textures:
        body += struct.pack(f"<{NAME_SIZE}sI", name.encode(), number)
    for format_, stage, code in codes:
        body += struct.pack("<3I", format_, stage, len(code)) + code

    # Drivers can crash on damaged shaders, so these are found before (FNV-1a)
    checksum = 0x811c9dc5
    for byte in body:
        checksum = (checksum ^ byte) * 0x01000193 & 0xffffffff
    output.write_bytes(b"RLSH" + struct.pack("<2I", VERSION, checksum) + body)


def write_header(output, source, shader):
    size, values, textures, codes = shader
    name = "".join(part[0].upper() + part[1:] for part in re.split(r"[^0-9A-Za-z]+", output.stem) if part) + "Shader"
    if name[0].isdigit():
        name = "_" + name

    lines = [f"// Generated from {source.name} by tools/make_shader.py, do not edit.", "#pragma once", "", '#include "reylib_shaders.h"', ""]
    places = {}
    for format_, stage, code in codes:
        places[format_, stage] = f"{{ {name}Code{len(places)}, {len(code)} }}"
        words = struct.unpack(f"<{len(code) // 4}I", code)
        lines.append(f"static const uint32_t {name}Code{len(places) - 1}[] =\n{{")
        lines += ["    " + ", ".join(f"0x{word:08x}" for word in words[i:i + 12]) + "," for i in range(0, len(words), 12)]
        lines += ["};", ""]

    if values:
        lines.append(f"static const RLShaderValue {name}Values[] =\n{{")
        types = {FLOAT: "RLSV_FLOAT", INT: "RLSV_INT"}
        lines += [f'    {{ "{value}", {types[type_]}, {components}, {count}, {offset} }},' for value, type_, components, count, offset in values]
        lines += ["};", ""]
    if textures:
        lines.append(f"static const RLShaderTexture {name}Textures[] =\n{{")
        lines += [f'    {{ "{texture}", {number} }},' for texture, number in textures]
        lines += ["};", ""]

    lines += [f"// For rlLoadShaderFromData", f"static const RLShaderData {name} =", "{", f"    {VERSION},", "    {"]
    for format_ in (DXIL, SPIRV, MSL):
        lines.append("        { " + ", ".join(places.get((format_, stage), "{ NULL, 0 }") for stage in range(len(STAGES))) + " },")
    lines += ["    },"]
    lines += [f"    {name + 'Values' if values else 'NULL'}, {len(values)}, {size},"]
    lines += [f"    {name + 'Textures' if textures else 'NULL'}, {len(textures)},"]
    lines += ["    NULL", "};", ""]
    output.write_text("\n".join(lines), encoding="utf-8", newline="\r\n" if os.name == "nt" else "\n")
    return name


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path, help="ends with .rlshader or .h")
    parser.add_argument("--dxc", help="the path of the compiler")
    parser.add_argument("--spirv-cross", help="the path of SPIRV-Cross, for Metal")
    options = parser.parse_args()

    if options.output.suffix not in (".rlshader", ".h"):
        fail("the output has to end with .rlshader or .h")
    if not options.source.is_file():
        fail(f"{options.source} does not exist")

    shader = make_shader(find_dxc(options.dxc), find_spirv_cross(options.spirv_cross), options.source)
    if options.output.suffix == ".h":
        print(f"wrote {write_header(options.output, options.source, shader)} to {options.output}")
    else:
        write_file(options.output, shader)
        print(f"wrote {options.output}")

    for name, type_, components, count, _ in shader[1]:
        kind = "float4x4" if components == 16 else ("float", "int")[type_] + (str(components) if components > 1 else "")
        print(f"    {kind} {name}" + (f"[{count}]" if count > 1 else ""))
    for name, number in shader[2]:
        print(f"    texture {name}, {number}")


if __name__ == "__main__":
    main()
