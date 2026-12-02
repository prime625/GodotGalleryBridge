Godot Gallery Bridge

Copy this folder into res://addons/gallery_bridge/.

Android:
- The GitHub Actions Android workflow builds the native .so binaries.
- The packaged addon contains bin/android/{arm64,arm32,x86_64,x86}/libgodot_gallery_bridge.so.
- Keep the .gdextension descriptor alongside the bin folder.

iOS:
- The iOS implementation is planned as a companion Godot iOS plugin.
- It will be packaged under res://ios/plugins/ with a .gdip descriptor and static library/XCFramework.
- The iOS backend is not included in this Android addon package yet.
