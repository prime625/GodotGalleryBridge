# Godot Gallery Bridge

A C++ GDExtension for saving Godot `Image` resources into Android's shared image
collection through Android `MediaStore`.

- C++ GDExtension only: no custom Java/Kotlin source and no AAR.
- PNG and JPEG output, selected from the filename extension.
- Returns a plain content-URI string to GDScript.
- Builds Android ARM64, ARM32, x86_64 and x86 libraries with GitHub Actions.
- Targets Android 10+ for the `RELATIVE_PATH` MediaStore workflow.

## Build all Android architectures

1. Push the project to GitHub's `main` or `master` branch, or run **Actions → Build Android GDExtension (All ABIs) → Run workflow**.
2. Wait for all four architecture jobs and the packaging job to finish.
3. Download the `GodotGalleryBridge-Android-All-ABIs` artifact.
4. Copy its `addons/gallery_bridge/` folder into your Godot project, replacing the previous version.
5. In the Android export preset, enable the architectures you want to ship. ARM64 is required for modern Google Play releases; ARM32 can be included for older 32-bit devices. x86 variants are mainly useful for emulators and compatible devices.

The package contains this layout:

```text
addons/gallery_bridge/
  gallery_bridge.gdextension
  bin/android/
    arm64/libgodot_gallery_bridge.so
    arm32/libgodot_gallery_bridge.so
    x86_64/libgodot_gallery_bridge.so
    x86/libgodot_gallery_bridge.so
```

## GDScript API

```gdscript
var gallery := GalleryBridge.new()

func save_png(image: Image) -> void:
    var result: Dictionary = gallery.save_image(
        image,
        "Bible App",
        "Psalm 119 105.png"
    )
    if result.get("ok", false):
        print("Saved: ", result["uri"])
    else:
        push_error(result.get("error", "Gallery save failed"))

func save_jpeg(image: Image) -> void:
    var result: Dictionary = gallery.save_image(
        image,
        "Bible App",
        "Psalm 119 105.jpg"
    )
    if result.get("ok", false):
        print("Saved: ", result["uri"])
    else:
        push_error(result.get("error", "Gallery save failed"))
```

`save_image(image: Image, album: String, filename: String) -> Dictionary`

- `.png` saves as PNG.
- `.jpg` and `.jpeg` save as JPEG at quality 0.92.
- An empty or unrecognised extension falls back to `.png`.
- On success the dictionary contains `ok`, `uri` (a GDScript String), `filename`, `album`, and `mime_type`.
- On failure it contains `ok = false` and an `error` message.

`is_available() -> bool` reports whether the Android Java bridge singletons are available. It does not guarantee that a save operation will succeed.

## Notes

- Android 10+ is the target. Older Android versions need a separate legacy storage-permission and MediaStore implementation.
- Inserting new media on Android 10+ normally does not require broad storage permission.
- The extension intentionally does not request `MANAGE_EXTERNAL_STORAGE`.
- For Android exports, include the ABI libraries corresponding to the architectures enabled in the export preset.
- Use the `godot-cpp` release matching Godot 4.7 (`10.0.0-stable`, API 4.7 in this workflow).
