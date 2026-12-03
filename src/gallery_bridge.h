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
    void _emit_image_saved(const Dictionary &p_result);

public:
    bool is_available() const;

    // Synchronous API retained for Android and existing projects.
    Dictionary save_image(
        const Ref<Image> &p_image,
        const String &p_album,
        const String &p_filename
    );

    // Cross-platform completion API. Emits image_saved(result) when finished.
    void save_image_async(
        const Ref<Image> &p_image,
        const String &p_album,
        const String &p_filename
    );
};

} // namespace godot

#endif // GALLERY_BRIDGE_H
