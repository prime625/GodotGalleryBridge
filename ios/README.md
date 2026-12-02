# iOS backend — planned

This directory is reserved for the iOS companion plugin.

Important platform distinction:

- Android currently uses this repository's C++ GDExtension (`.gdextension`) and `.so` binaries.
- Godot's documented iOS plugin integration uses a static `.a` library or an `.xcframework` plus a `.gdip` descriptor, placed under `res://ios/plugins/`.
- iOS plugin methods are exposed through an iOS plugin singleton, so the GDScript-facing facade needs to bridge that singleton while preserving the same high-level operations.

The iOS implementation will use Objective-C++ (`.mm`) and Apple's Photos framework (`Photos` / `PHPhotoLibrary`). It is intentionally not stubbed into a fake binary or marked as supported until it has a real macOS/Xcode build and device test.

Next implementation steps:

1. Add the iOS plugin initialization and singleton bridge.
2. Implement image encoding and saving through `PHPhotoLibrary`.
3. Add photo-library authorization handling and custom album support.
4. Build device and simulator slices and package the static libraries as an XCFramework.
5. Add the `.gdip` descriptor and iOS export instructions.
6. Test on a physical iPhone or iPad.
