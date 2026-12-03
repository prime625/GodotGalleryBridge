#ifndef GALLERY_IOS_H
#define GALLERY_IOS_H

#include <functional>

#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

bool ios_gallery_is_available();

/// Saves encoded PNG/JPEG data to the iOS Photos library.
/// Completion is invoked on the main thread with a result Dictionary.
void ios_gallery_save_image(
    const PackedByteArray &p_image_data,
    const String &p_album,
    const String &p_filename,
    const String &p_mime_type,
    std::function<void(Dictionary)> p_completion
);

/// Saves MP4 video bytes to Photos and optionally adds them to an album.
/// Completion is invoked on the main thread with a result Dictionary.
void ios_gallery_save_video(
    const PackedByteArray &p_video_data,
    const String &p_album,
    const String &p_filename,
    std::function<void(Dictionary)> p_completion
);

} // namespace godot

#endif // GALLERY_IOS_H
