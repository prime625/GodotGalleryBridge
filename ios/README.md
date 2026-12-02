# iOS Photos backend — native implementation stage

This stage adds the platform-native Photos saving layer in Objective-C++.
It is deliberately separate from the Android MediaStore implementation.

## Added files

- `ios/Photos/GalleryBridgePhotos.h`
- `ios/Photos/GalleryBridgePhotos.mm`

## Current native helper API

`GBSaveImageToPhotos(NSData *image_data, NSString *album_name, completion)`

- Accepts encoded PNG or JPEG bytes.
- Requests Photos read/write authorization when needed.
- Saves the image to the user's Photos library.
- If an album title is supplied, adds the image to that album.
- Creates the album if it does not already exist.
- Returns the new `PHAsset.localIdentifier` asynchronously.
- Delivers completion on the main queue.

`GBRequestPhotoLibraryAccess(completion)` can be called separately to request/check authorization.

## Important integration status

These files are the Photos backend core, **not yet a complete Godot iOS plugin**.
They do not register a Godot singleton and do not produce an `.xcframework` by themselves.
The next stage is to add the Godot iOS plugin bridge, expose asynchronous methods/signals to GDScript,
add the `.gdip` descriptor, and build device/simulator slices on macOS with Xcode.

The native implementation requires the iOS `Photos.framework` and `UIKit.framework`.

The exported app must provide both privacy strings in its Info.plist:

- `NSPhotoLibraryUsageDescription`
- `NSPhotoLibraryAddUsageDescription`

This implementation requests read/write authorization because adding images to named albums requires album access.

## API design note

Unlike Android MediaStore insertion, Photos writes are asynchronous. The final shared API should therefore
report completion through a signal or callback instead of pretending the iOS save completed synchronously.
The returned `PHAsset.localIdentifier` is an iOS Photos identifier, not a `content://` URI.
