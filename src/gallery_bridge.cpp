#include "gallery_bridge.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

#ifdef ANDROID_ENABLED
#include "platforms/android/gallery_android.h"
#elif defined(IOS_ENABLED)
#include "platforms/ios/gallery_ios.h"
#endif

using namespace godot;

namespace {

bool encode_image(
    const Ref<Image> &p_image,
    const String &p_filename,
    PackedByteArray &r_data,
    String &r_filename,
    String &r_mime_type
) {
    r_filename = p_filename.strip_edges();
    if (r_filename.is_empty()) {
        r_filename = "godot_image.png";
    }

    String lower_filename = r_filename.to_lower();
    bool use_jpeg = lower_filename.ends_with(".jpg") || lower_filename.ends_with(".jpeg");
    if (use_jpeg) {
        r_data = p_image->save_jpg_to_buffer(0.92f);
        r_mime_type = "image/jpeg";
    } else {
        if (!lower_filename.ends_with(".png")) {
            r_filename += ".png";
        }
        r_data = p_image->save_png_to_buffer();
        r_mime_type = "image/png";
    }
    return !r_data.is_empty();
}

Dictionary make_error(const String &p_message) {
    Dictionary result;
    result["ok"] = false;
    result["error"] = p_message;
    return result;
}

} // namespace

void GalleryBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_available"), &GalleryBridge::is_available);
    ClassDB::bind_method(
        D_METHOD("save_image", "image", "album", "filename"),
        &GalleryBridge::save_image
    );
    ClassDB::bind_method(
        D_METHOD("save_image_async", "image", "album", "filename"),
        &GalleryBridge::save_image_async
    );
    ADD_SIGNAL(MethodInfo("image_saved", PropertyInfo(Variant::DICTIONARY, "result")));
}

bool GalleryBridge::is_available() const {
#ifdef ANDROID_ENABLED
    return android_gallery_is_available();
#elif defined(IOS_ENABLED)
    return ios_gallery_is_available();
#else
    return false;
#endif
}

Dictionary GalleryBridge::save_image(
    const Ref<Image> &p_image,
    const String &p_album,
    const String &p_filename
) {
    if (p_image.is_null() || p_image->is_empty()) {
        return make_error("The supplied Image is null or empty.");
    }

#ifdef ANDROID_ENABLED
    return android_gallery_save_image(p_image, p_album, p_filename);
#elif defined(IOS_ENABLED)
    return make_error("iOS Photos saving is asynchronous. Use save_image_async() and listen for image_saved.");
#else
    return make_error("GalleryBridge is only available on Android and iOS.");
#endif
}

void GalleryBridge::save_image_async(
    const Ref<Image> &p_image,
    const String &p_album,
    const String &p_filename
) {
    if (p_image.is_null() || p_image->is_empty()) {
        emit_signal("image_saved", make_error("The supplied Image is null or empty."));
        return;
    }

#ifdef ANDROID_ENABLED
    emit_signal("image_saved", android_gallery_save_image(p_image, p_album, p_filename));
#elif defined(IOS_ENABLED)
    PackedByteArray image_data;
    String filename;
    String mime_type;
    if (!encode_image(p_image, p_filename, image_data, filename, mime_type)) {
        emit_signal("image_saved", make_error("Godot could not encode the image."));
        return;
    }

    Ref<GalleryBridge> keep_alive(this);
    ios_gallery_save_image(
        image_data,
        p_album,
        filename,
        mime_type,
        [keep_alive](Dictionary p_result) mutable {
            if (keep_alive.is_valid()) {
                keep_alive->emit_signal("image_saved", p_result);
            }
        }
    );
#else
    emit_signal("image_saved", make_error("GalleryBridge is only available on Android and iOS."));
#endif
}

void GalleryBridge::_emit_image_saved(const Dictionary &p_result) {
    emit_signal("image_saved", p_result);
}
