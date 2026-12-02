#include "gallery_bridge.h"
#include "platforms/android/gallery_android.h"

using namespace godot;

void GalleryBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_available"), &GalleryBridge::is_available);
    ClassDB::bind_method(
        D_METHOD("save_image", "image", "album", "filename"),
        &GalleryBridge::save_image
    );
}

bool GalleryBridge::is_available() const {
#ifdef ANDROID_ENABLED
    return android_gallery_is_available();
#else
    return false;
#endif
}

Dictionary GalleryBridge::save_image(
    const Ref<Image> &p_image,
    const String &p_album,
    const String &p_filename
) {
    Dictionary result;
    result["ok"] = false;

    if (p_image.is_null() || p_image->is_empty()) {
        result["error"] = "The supplied Image is null or empty.";
        return result;
    }

#ifdef ANDROID_ENABLED
    return android_gallery_save_image(p_image, p_album, p_filename);
#elif defined(IOS_ENABLED)
    result["error"] = "The iOS Photos backend has not been implemented yet.";
    return result;
#else
    result["error"] = "GalleryBridge currently supports Android only.";
    return result;
#endif
}
