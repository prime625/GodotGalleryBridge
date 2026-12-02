#ifndef GALLERY_BRIDGE_H
#define GALLERY_BRIDGE_H

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class GalleryBridge : public RefCounted {
    GDCLASS(GalleryBridge, RefCounted)

protected:
    static void _bind_methods();

public:
    bool is_available() const;
    Dictionary save_image(
        const Ref<Image> &p_image,
        const String &p_album,
        const String &p_filename
    );
};

} // namespace godot

#endif