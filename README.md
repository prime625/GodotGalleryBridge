# Godot Gallery Bridge

Godot Gallery Bridge is being organized as a cross-platform gallery library.
The Android backend is working and is preserved in this refactor.

## Current status

- Android: working C++ GDExtension.
- Android ABIs: ARM64, ARM32, x86_64 and x86 are built by GitHub Actions.
- PNG and JPEG saving: supported on Android.
- iOS: planned; not implemented in this restructuring step.

## Source layout

```text
src/
  gallery_bridge.cpp             Shared GDExtension-facing API
  gallery_bridge.h               Shared GalleryBridge class
  register_types.cpp             GDExtension registration
  register_types.h
  platforms/
    android/
      gallery_android.cpp        Existing, working MediaStore backend
      gallery_android.h          Android backend interface

ios/
  README.md                      iOS implementation notes
```

The public Android GDScript API remains unchanged:

```gdscript
var gallery := GalleryBridge.new()

var result: Dictionary = gallery.save_image(
    image,
    "Bible App",
    "Psalm 119 105.png"
)

if result.get("ok", false):
    print("Saved: ", result["uri"])
else:
    push_error(result.get("error", "Gallery save failed"))
```

## Build Android

Push to `main` or `master`, or manually run **Actions → Build Android GDExtension (All ABIs)**.

The workflow builds four separate `.so` binaries and packages the addon:

```text
addons/gallery_bridge/
  gallery_bridge.gdextension
  bin/android/
    arm64/libgodot_gallery_bridge.so
    arm32/libgodot_gallery_bridge.so
    x86_64/libgodot_gallery_bridge.so
    x86/libgodot_gallery_bridge.so
```

Copy the packaged `addons/gallery_bridge/` folder into your Godot project.

## iOS direction

iOS is not just another `.so` target. Godot's documented iOS plugin mechanism uses a static `.a` library or an `.xcframework`, together with a `.gdip` plugin descriptor, placed under `res://ios/plugins/`. It is enabled in the iOS export preset.

For that reason, the iOS implementation will be added as a companion native iOS plugin using Objective-C++ and Apple's Photos framework. We will keep its GDScript-facing operations aligned with the Android API, while respecting the different iOS plugin-loading mechanism.

The iOS backend is deliberately not advertised as working yet. The current Android GDExtension remains unchanged in behavior.

## Requirements

- Godot 4.7.x.
- Matching `godot-cpp` release (`10.0.0-stable`, API 4.7 in the Android workflow).
- Android SDK and NDK for Android builds.
- macOS and Xcode for building and exporting the iOS plugin and app.
