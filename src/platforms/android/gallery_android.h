#ifndef GALLERY_ANDROID_H
#define GALLERY_ANDROID_H

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

bool android_gallery_is_available();
Dictionary android_gallery_save_image(
    const Ref<Image> &p_image,
    const String &p_album,
    const String &p_filename
);

Dictionary android_gallery_save_video(
    const PackedByteArray &p_video_data,
    const String &p_album,
    const String &p_filename
);

} // namespace godot

#endif
