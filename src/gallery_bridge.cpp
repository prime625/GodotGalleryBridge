#include "gallery_bridge.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

using namespace godot;

static Object *variant_object(const Variant &value) {
    if (value.get_type() != Variant::OBJECT) {
        return nullptr;
    }
    return value;
}

void GalleryBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_available"), &GalleryBridge::is_available);
    ClassDB::bind_method(
        D_METHOD("save_image", "image", "album", "filename"),
        &GalleryBridge::save_image
    );
}

bool GalleryBridge::is_available() const {
#ifdef ANDROID_ENABLED
    Engine *engine = Engine::get_singleton();
    return engine->has_singleton("JavaClassWrapper")
        && engine->has_singleton("AndroidRuntime");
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

#ifndef ANDROID_ENABLED
    result["error"] = "GalleryBridge can only save to Android Gallery on Android.";
    return result;
#else
    Engine *engine = Engine::get_singleton();

    if (!engine->has_singleton("JavaClassWrapper") ||
        !engine->has_singleton("AndroidRuntime")) {
        result["error"] = "JavaClassWrapper or AndroidRuntime is unavailable.";
        return result;
    }

    Object *java_wrapper = engine->get_singleton("JavaClassWrapper");
    Object *android_runtime = engine->get_singleton("AndroidRuntime");

    Variant context_value = android_runtime->call("getApplicationContext");
    Object *context = variant_object(context_value);
    if (context == nullptr) {
        result["error"] = "AndroidRuntime did not return an application context.";
        return result;
    }

    Variant media_class_value = java_wrapper->call(
        "wrap", String("android.provider.MediaStore$Images$Media")
    );
    Variant values_class_value = java_wrapper->call(
        "wrap", String("android.content.ContentValues")
    );

    Object *media_class = variant_object(media_class_value);
    Object *values_class = variant_object(values_class_value);
    if (media_class == nullptr || values_class == nullptr) {
        result["error"] = "Could not wrap Android MediaStore classes.";
        return result;
    }

    PackedByteArray png = p_image->save_png_to_buffer();
    if (png.is_empty()) {
        result["error"] = "Godot could not encode the image as PNG.";
        return result;
    }

    Variant collection_uri = media_class->get("EXTERNAL_CONTENT_URI");

    Variant values_value = values_class->call("ContentValues");
    Object *values = variant_object(values_value);
    if (values == nullptr) {
        result["error"] = "Could not create Android ContentValues.";
        return result;
    }

    String album = p_album.strip_edges();
    if (album.is_empty()) {
        album = "Godot";
    }
    String filename = p_filename.strip_edges();
    if (filename.is_empty()) {
        filename = "godot_image.png";
    }
    if (!filename.to_lower().ends_with(".png")) {
        filename += ".png";
    }

    values->call("put", String("display_name"), filename);
    values->call("put", String("mime_type"), String("image/png"));
    values->call("put", String("relative_path"), String("Pictures/") + album);

    Variant resolver_value = context->call("getContentResolver");
    Object *resolver = variant_object(resolver_value);
    if (resolver == nullptr) {
        result["error"] = "Could not access Android ContentResolver.";
        return result;
    }

    Variant uri_value = resolver->call("insert", collection_uri, values_value);

    Object *java_wrapper = engine->get_singleton("JavaClassWrapper");

    Variant exception = java_wrapper->call("get_exception");

    if (exception.get_type() != Variant::NIL) {
        result["error"] = String("Android exception: ") + exception.to_string();
        return result;
    }

Object *uri = variant_object(uri_value);

if (uri == nullptr) {
    result["error"] = "MediaStore returned null without a Java exception.";
    return result;
}

    Variant stream_value = resolver->call("openOutputStream", uri_value);
    Object *stream = variant_object(stream_value);
    if (stream == nullptr) {
        result["error"] = "Could not open the MediaStore output stream.";
        return result;
    }

    // JavaClassWrapper marshals the PackedByteArray to Java byte[].
    stream->call("write", png);
    stream->call("flush");
    stream->call("close");

    result["ok"] = true;
    result["uri"] = String(uri_value);
    return result;
#endif
}