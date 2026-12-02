# Godot Gallery Bridge

A C++ GDExtension starter for saving Godot `Image` resources into Android's shared
Pictures collection through Android's `MediaStore`.

**No custom Java/Kotlin source and no AAR are included.** The C++ extension uses
Godot 4.4+'s built-in `JavaClassWrapper` and `AndroidRuntime` singletons to reach
the Android framework. JNI itself is still involved internally, but Godot owns
the JNI bridge.

## Status

This is the first buildable project scaffold. The GitHub Actions workflow builds
the Android ARM64 `.so`. Runtime MediaStore behaviour must be tested in an
Android export; the desktop editor cannot validate Android gallery access.

## Requirements

- Godot 4.7.x (the `godot-cpp` 4.7 branch)
- Android export template / Android SDK and NDK for exporting the game
- GitHub Actions for compiling the extension
- Android 10+ recommended

## Build on GitHub

1. Create a new GitHub repository.
2. Upload the contents of this folder.
3. Push to the `main` branch (or run **Actions → Build Android GDExtension → Run workflow**).
4. Download the `GodotGalleryBridge-android-arm64` artifact.
5. Copy the resulting `bin/android/libgodot_gallery_bridge.so` into your Godot
   project's `addons/gallery_bridge/bin/android/` folder.
6. Copy `addons/gallery_bridge/gallery_bridge.gdextension` beside the binary.

The workflow currently builds ARM64 only. Other ABIs can be added later.

## Add to a Godot project

Copy `addons/gallery_bridge/` into your project. The `.gdextension` file points
to the Android ARM64 binary. Add the extension to the project and restart Godot.

Example:

```gdscript
extends Node

func _on_save_pressed() -> void:
    var image: Image = $TextureRect.texture.get_image()
    var result: Dictionary = GalleryBridge.save_image(
        image,
        "Bible App",
        "Psalm 119 105.png"
    )

    if result.get("ok", false):
        print("Saved: ", result.get("uri", ""))
    else:
        push_error(result.get("error", "Gallery save failed"))
```

API:

```gdscript
GalleryBridge.is_available() -> bool
GalleryBridge.save_image(image: Image, album: String, filename: String) -> Dictionary
```

The result dictionary is `{ "ok": true, "uri": "content://..." }` on success,
or `{ "ok": false, "error": "..." }` on failure.

## Important Android notes

- `MediaStore` is used instead of writing directly into private `user://` storage.
- On Android 10+, inserting a new image into MediaStore normally does not require
  broad storage permission.
- The app must be exported for Android. Calls on desktop return a clear error.
- AndroidRuntime availability depends on the Godot Android runtime. If the
  singleton is unavailable in a particular editor/export build, the method
  reports that instead of pretending the image was saved.
- The extension intentionally does not request `MANAGE_EXTERNAL_STORAGE`.
- For Android 9 and older, a legacy storage-permission path would be needed;
  this first version targets Android 10+.

## Build details

The project vendors no engine source. GitHub Actions checks out `godot-cpp`
branch `4.7`, installs SCons, and builds `template_release` for Android ARM64.

If your installed Godot minor version differs, use the matching `godot-cpp`
branch. GDExtension binaries must match the Godot ABI/API version they were built
against.
