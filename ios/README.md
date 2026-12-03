# iOS backend — GDExtension XCFramework

The iOS backend is implemented as an Objective-C++ source file and compiled into the same C++ GDExtension API used on Android.

## Architecture

- Android: shared GDExtension `.so` binaries, using the existing MediaStore backend.
- iOS: static GDExtension libraries packaged as device + simulator XCFrameworks.
- The iOS implementation uses Apple's Photos framework (`PHPhotoLibrary`, `PHAssetCreationRequest`, and `PHAssetCollectionChangeRequest`).
- `GalleryBridge.save_image()` remains synchronous on Android. iOS Photos writes are asynchronous, so use `save_image_async()` and listen for the `image_saved(result)` signal. The async method is available on both platforms.

## Required iOS privacy descriptions

Add these keys to the exported iOS app's `Info.plist` (or the custom Info.plist used by the export pipeline):

```xml
<key>NSPhotoLibraryUsageDescription</key>
<string>Gallery Bridge needs access to save images and organize them into albums.</string>
<key>NSPhotoLibraryAddUsageDescription</key>
<string>Gallery Bridge saves images you choose to your Photos library.</string>
```

Read/write Photos authorization is requested because custom album lookup and creation require library access. The app should explain this purpose clearly to users.

## Build

Run **Actions → Build iOS GDExtension (XCFramework)**. The workflow builds:

- `libgodot_gallery_bridge.ios.template_debug.xcframework`
- `libgodot_gallery_bridge.ios.template_release.xcframework`
- matching `libgodot-cpp` XCFramework dependencies

The package is intended for Godot 4.7.x and the matching `godot-cpp` `10.0.0-stable` revision.

## GDScript example

```gdscript
var gallery := GalleryBridge.new()

gallery.image_saved.connect(_on_gallery_image_saved)
gallery.save_image_async(image, "Bible App", "Psalm 119 105.png")

func _on_gallery_image_saved(result: Dictionary) -> void:
    if result.get("ok", false):
        print("Saved Photos asset: ", result.get("asset_identifier", result.get("uri", "")))
    else:
        push_error(result.get("error", "Gallery save failed"))
```

The iOS result returns `asset_identifier` (a Photos local identifier); Android returns `uri` (a MediaStore content URI).

## Testing notes

- The GDExtension is not expected to load in the iOS simulator through the regular Android workflow; use an iOS export with the generated XCFrameworks.
- A physical iPhone/iPad test is still required to verify permission prompts, saving, and custom album creation.
- The macOS GitHub Actions workflow has not been run from this source package yet. Treat the first Actions run as a build validation step.


## MP4 video saving

The shared GDExtension API exposes `save_video_async(path, album, filename)` and
emits `video_saved(result)` after the Photos Framework finishes. The initial
implementation submits MP4 bytes using `PHAssetCreationRequest` and
`PHAssetResourceTypeVideo`. The complete source file is currently buffered in
memory before submission; use moderate-sized clips until streaming/file-URL
support is implemented.
