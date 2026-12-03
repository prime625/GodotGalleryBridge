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


MP4 video saving
----------------
Connect to video_saved before calling save_video_async():

    gallery.video_saved.connect(_on_video_saved)
    gallery.save_video_async("user://clip.mp4", "My Album", "clip.mp4")

The source path may be res://, user://, or an absolute path. The first implementation
loads the complete MP4 into memory before handing it to MediaStore or Photos, so
moderate-sized clips are recommended. Android saves under Movies/<album>; iOS adds
the asset to a Photos album with the requested name.
