#!/usr/bin/env python
import os
from SCons.Script import ARGUMENTS, Glob, SConscript

godot_cpp_dir = os.environ.get("GODOT_CPP_DIR", "godot-cpp")
if not os.path.isdir(godot_cpp_dir):
    raise RuntimeError("godot-cpp not found. Clone godot-cpp into ./godot-cpp.")

platform = ARGUMENTS.get("platform", "android")
env = SConscript(os.path.join(godot_cpp_dir, "SConstruct"))
env.Append(CPPPATH=["src"])

if platform == "android":
    sources = Glob("src/*.cpp") + Glob("src/platforms/android/*.cpp")
    library = env.SharedLibrary(
        target="bin/android/libgodot_gallery_bridge",
        source=sources,
    )
elif platform == "ios":
    # iOS GDExtensions are linked into the exported app as static libraries.
    # Objective-C++ modules auto-link Foundation, Photos and UIKit frameworks.
    env.Append(CXXFLAGS=["-fobjc-arc", "-fmodules", "-fcxx-modules"])
    sources = Glob("src/*.cpp") + Glob("src/platforms/ios/*.mm")
    library = env.StaticLibrary(
        target="bin/ios/libgodot_gallery_bridge",
        source=sources,
    )
else:
    raise RuntimeError("Supported platforms are android and ios.")

Default(library)
