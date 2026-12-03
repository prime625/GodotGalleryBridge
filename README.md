# Godot Gallery Bridge

A cross-platform Godot 4.7 GDExtension for saving images and MP4 videos into the device photo library.

## Current implementation

- Android: working C++ GDExtension using MediaStore; four ABIs are built by the Android workflow.
- iOS: Objective-C++ Photos backend integrated into the same GDExtension class; built as static device/simulator XCFrameworks by the iOS workflow.
- Image formats: PNG and JPEG.
- Video format: MP4 (`video/mp4`).
- Video saving accepts `res://`, `user://`, or absolute file paths.
- Video saving currently buffers the complete file in memory; use moderate-sized clips until a streaming implementation is added.
- iOS Photos operations are asynchronous and report completion through `image_saved(result)` and `video_saved(result)`.

## GDScript API

```gdscript
var gallery := GalleryBridge.new()

# Available on both Android and iOS. Connect before calling so the
# synchronous Android completion cannot be missed.
gallery.image_saved.connect(_on_gallery_image_saved)
gallery.save_image_async(image, "Bible App", "Psalm 119 105.png")

# Save an MP4 from res://, user://, or an absolute path.
gallery.video_saved.connect(_on_gallery_video_saved)
gallery.save_video_async("user://recordings/sermon.mp4", "Bible App", "Sermon.mp4")

func _on_gallery_video_saved(result: Dictionary) -> void:
    if result.get("ok", false):
        var saved_id: String = result.get("uri", result.get("asset_identifier", ""))
        print("Video saved: ", saved_id)
    else:
        push_error(result.get("error", "Video save failed"))

func _on_gallery_image_saved(result: Dictionary) -> void:
    if result.get("ok", false):
        var saved_id: String = result.get("uri", result.get("asset_identifier", ""))
        print("Image saved: ", saved_id)
    else:
        push_error(result.get("error", "Gallery save failed"))
```

The existing synchronous method remains available on Android:

```gdscript
var result: Dictionary = gallery.save_image(image, "Bible App", "Psalm 119 105.png")
```

On iOS, call `save_image_async()` because Photos authorization and library writes are asynchronous.

### Result fields

- Android success: `ok`, `uri`, `filename`, `album`, `mime_type`.
- iOS success: `ok`, `asset_identifier`, `filename`, `album`, `mime_type`, and `media_type` for videos.
- Video success: Android returns `uri`; iOS returns `asset_identifier`; both include `filename`, `album`, `mime_type`, and `media_type`.
- Failure: `ok = false`, `error`.

## Repository layout

```text
src/
  gallery_bridge.cpp
  gallery_bridge.h
  register_types.cpp
  register_types.h
  platforms/
    android/   # MediaStore C++ backend
    ios/       # Photos Objective-C++ backend

ios/           # iOS build and permission notes
addons/gallery_bridge/
  gallery_bridge.gdextension
  bin/          # CI-produced Android .so and iOS XCFrameworks
.github/workflows/
  build-android.yml
  build-ios.yml
```

## Android build

Run **Actions → Build Android GDExtension (All ABIs)**. It builds ARM64, ARM32, x86_64 and x86 binaries.

## iOS build

Run **Actions → Build iOS GDExtension (XCFramework)** on GitHub. It uses a macOS runner with Xcode to build device and simulator slices for debug and release, then packages both the extension and matching `godot-cpp` dependency as XCFrameworks.

For iOS export, add `NSPhotoLibraryUsageDescription` and `NSPhotoLibraryAddUsageDescription` to the exported app's `Info.plist`. See `ios/README.md`.

## Version alignment

The project targets Godot 4.7.x and `godot-cpp` `10.0.0-stable` / API 4.7. Keep the extension and `godot-cpp` revisions aligned.

## Validation status

Android image saving was tested successfully, and the iOS XCFramework workflow has passed in GitHub Actions. Runtime testing on a physical iOS device has not yet been performed.
