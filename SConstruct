#!/usr/bin/env python
import os
from SCons.Script import Glob, SConscript

godot_cpp_dir = os.environ.get("GODOT_CPP_DIR", "godot-cpp")
if not os.path.isdir(godot_cpp_dir):
    raise RuntimeError("godot-cpp not found. Clone godot-cpp into ./godot-cpp.")

env = SConscript(os.path.join(godot_cpp_dir, "SConstruct"))
env.Append(CPPPATH=["src"])

sources = Glob("src/*.cpp")
library = env.SharedLibrary(
    target="bin/android/libgodot_gallery_bridge",
    source=sources,
)
Default(library)