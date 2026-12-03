#include "gallery_android.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

using namespace godot;

namespace {

Object *variant_object(const Variant &value) {
    if (value.get_type() != Variant::OBJECT) {
        return nullptr;
    }
    return value;
}

String get_java_exception(Object *java_wrapper) {
    if (java_wrapper == nullptr) {
        return "JavaClassWrapper is unavailable.";
    }

    Variant exception = java_wrapper->call("get_exception");
    if (exception.get_type() == Variant::NIL || variant_object(exception) == nullptr) {
        return "";
    }

    Object *exception_object = variant_object(exception);
    Variant message = exception_object->call("toString");
    return message.get_type() == Variant::NIL ? exception.stringify() : message.stringify();
}

String get_java_object_string(Object *java_object) {
    if (java_object == nullptr) {
        return "";
    }
    Variant value = java_object->call("toString");
    return value.get_type() == Variant::NIL ? String() : value.stringify();
}

} // namespace

namespace godot {

bool android_gallery_is_available() {
#ifdef ANDROID_ENABLED
    Engine *engine = Engine::get_singleton();
    return engine->has_singleton("JavaClassWrapper") &&
        engine->has_singleton("AndroidRuntime");
#else
    return false;
#endif
}

Dictionary android_gallery_save_image(
    const Ref<Image> &p_image,
    const String &p_album,
    const String &p_filename
) {
    Dictionary result;
    result["ok"] = false;

#ifndef ANDROID_ENABLED
    result["error"] = "The Android Gallery backend is only available on Android.";
    return result;
#else
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("JavaClassWrapper") || !engine->has_singleton("AndroidRuntime")) {
        result["error"] = "JavaClassWrapper or AndroidRuntime is unavailable.";
        return result;
    }

    Object *java_wrapper = engine->get_singleton("JavaClassWrapper");
    Object *android_runtime = engine->get_singleton("AndroidRuntime");

    Variant context_value = android_runtime->call("getActivity");
    String java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not get Android Activity: ") + java_error;
        return result;
    }
    Object *context = variant_object(context_value);
    if (context == nullptr) {
        result["error"] = "AndroidRuntime.getActivity() returned null.";
        return result;
    }

    String filename = p_filename.strip_edges();
    if (filename.is_empty()) {
        filename = "godot_image.png";
    }
    String lower_filename = filename.to_lower();
    bool use_jpeg = lower_filename.ends_with(".jpg") || lower_filename.ends_with(".jpeg");
    if (!use_jpeg && !lower_filename.ends_with(".png")) {
        filename += ".png";
    }

    PackedByteArray image_data;
    String mime_type;
    if (use_jpeg) {
        image_data = p_image->save_jpg_to_buffer(0.92f);
        mime_type = "image/jpeg";
    } else {
        image_data = p_image->save_png_to_buffer();
        mime_type = "image/png";
    }
    if (image_data.is_empty()) {
        result["error"] = "Godot could not encode the image.";
        return result;
    }

    Variant uri_class_value = java_wrapper->call("wrap", String("android.net.Uri"));
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not wrap android.net.Uri: ") + java_error;
        return result;
    }
    Object *uri_class = variant_object(uri_class_value);
    if (uri_class == nullptr) {
        result["error"] = "Could not wrap Android Uri class.";
        return result;
    }

    Variant collection_uri = uri_class->call(
        "parse", String("content://media/external/images/media")
    );
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not create MediaStore URI: ") + java_error;
        return result;
    }
    if (variant_object(collection_uri) == nullptr) {
        result["error"] = "Android Uri.parse returned a null URI.";
        return result;
    }

    Variant values_class_value = java_wrapper->call(
        "wrap", String("android.content.ContentValues")
    );
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not wrap ContentValues: ") + java_error;
        return result;
    }
    Object *values_class = variant_object(values_class_value);
    if (values_class == nullptr) {
        result["error"] = "Could not wrap Android ContentValues class.";
        return result;
    }

    Variant values_value = values_class->call("ContentValues");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not create ContentValues: ") + java_error;
        return result;
    }
    Object *values = variant_object(values_value);
    if (values == nullptr) {
        result["error"] = "Could not create Android ContentValues.";
        return result;
    }

    String album = p_album.strip_edges();
    if (album.is_empty()) {
        album = "Godot";
    }
    album = album.replace("/", "_").replace("\\", "_");
    filename = filename.get_file();

    values->call("put", String("_display_name"), filename);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set image filename: ") + java_error;
        return result;
    }
    values->call("put", String("mime_type"), mime_type);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set image MIME type: ") + java_error;
        return result;
    }
    values->call("put", String("relative_path"), String("Pictures/") + album);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set image folder: ") + java_error;
        return result;
    }

    Variant resolver_value = context->call("getContentResolver");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not access ContentResolver: ") + java_error;
        return result;
    }
    Object *resolver = variant_object(resolver_value);
    if (resolver == nullptr) {
        result["error"] = "Could not access Android ContentResolver.";
        return result;
    }

    Variant uri_value = resolver->call("insert", collection_uri, values_value);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("MediaStore insert failed: ") + java_error;
        return result;
    }
    Object *uri = variant_object(uri_value);
    if (uri == nullptr) {
        result["error"] = "MediaStore returned null without a Java exception.";
        return result;
    }

    Variant stream_value = resolver->call("openOutputStream", uri_value);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not open MediaStore output stream: ") + java_error;
        return result;
    }
    Object *stream = variant_object(stream_value);
    if (stream == nullptr) {
        result["error"] = "Could not open the MediaStore output stream.";
        return result;
    }

    stream->call("write", image_data);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not write image data: ") + java_error;
        return result;
    }
    stream->call("flush");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not flush image data: ") + java_error;
        return result;
    }
    stream->call("close");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not close image output stream: ") + java_error;
        return result;
    }

    String saved_uri = get_java_object_string(uri);
    result["ok"] = true;
    result["uri"] = saved_uri;
    result["filename"] = filename;
    result["album"] = album;
    result["mime_type"] = mime_type;
    return result;
#endif
}


Dictionary android_gallery_save_video(
    const PackedByteArray &p_video_data,
    const String &p_album,
    const String &p_filename
) {
    Dictionary result;
    result["ok"] = false;

#ifndef ANDROID_ENABLED
    result["error"] = "The Android Gallery backend is only available on Android.";
    return result;
#else
    if (p_video_data.is_empty()) {
        result["error"] = "The supplied video data is empty.";
        return result;
    }

    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("JavaClassWrapper") || !engine->has_singleton("AndroidRuntime")) {
        result["error"] = "JavaClassWrapper or AndroidRuntime is unavailable.";
        return result;
    }

    Object *java_wrapper = engine->get_singleton("JavaClassWrapper");
    Object *android_runtime = engine->get_singleton("AndroidRuntime");
    Variant context_value = android_runtime->call("getActivity");
    String java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not get Android Activity: ") + java_error;
        return result;
    }
    Object *context = variant_object(context_value);
    if (context == nullptr) {
        result["error"] = "AndroidRuntime.getActivity() returned null.";
        return result;
    }

    String filename = p_filename.strip_edges();
    if (filename.is_empty()) filename = "godot_video.mp4";
    if (!filename.to_lower().ends_with(".mp4")) filename = filename.get_basename() + ".mp4";
    filename = filename.get_file();

    String album = p_album.strip_edges();
    if (album.is_empty()) album = "Godot";
    album = album.replace("/", "_").replace("\\", "_");

    Variant uri_class_value = java_wrapper->call("wrap", String("android.net.Uri"));
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not wrap android.net.Uri: ") + java_error;
        return result;
    }
    Object *uri_class = variant_object(uri_class_value);
    if (uri_class == nullptr) {
        result["error"] = "Could not wrap Android Uri class.";
        return result;
    }

    Variant collection_uri = uri_class->call(
        "parse", String("content://media/external/video/media")
    );
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not create MediaStore video URI: ") + java_error;
        return result;
    }
    if (variant_object(collection_uri) == nullptr) {
        result["error"] = "Android Uri.parse returned a null video URI.";
        return result;
    }

    Variant values_class_value = java_wrapper->call("wrap", String("android.content.ContentValues"));
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not wrap ContentValues: ") + java_error;
        return result;
    }
    Object *values_class = variant_object(values_class_value);
    if (values_class == nullptr) {
        result["error"] = "Could not wrap Android ContentValues class.";
        return result;
    }

    Variant values_value = values_class->call("ContentValues");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not create ContentValues: ") + java_error;
        return result;
    }
    Object *values = variant_object(values_value);
    if (values == nullptr) {
        result["error"] = "Could not create Android ContentValues.";
        return result;
    }

    values->call("put", String("_display_name"), filename);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set video filename: ") + java_error;
        return result;
    }
    values->call("put", String("mime_type"), String("video/mp4"));
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set video MIME type: ") + java_error;
        return result;
    }
    values->call("put", String("relative_path"), String("Movies/") + album);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not set video folder: ") + java_error;
        return result;
    }

    Variant resolver_value = context->call("getContentResolver");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not access ContentResolver: ") + java_error;
        return result;
    }
    Object *resolver = variant_object(resolver_value);
    if (resolver == nullptr) {
        result["error"] = "Could not access Android ContentResolver.";
        return result;
    }

    Variant uri_value = resolver->call("insert", collection_uri, values_value);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("MediaStore video insert failed: ") + java_error;
        return result;
    }
    Object *uri = variant_object(uri_value);
    if (uri == nullptr) {
        result["error"] = "MediaStore returned null while creating the video entry.";
        return result;
    }

    Variant stream_value = resolver->call("openOutputStream", uri_value);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not open video output stream: ") + java_error;
        return result;
    }
    Object *stream = variant_object(stream_value);
    if (stream == nullptr) {
        result["error"] = "Could not open the MediaStore video output stream.";
        return result;
    }

    stream->call("write", p_video_data);
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        stream->call("close");
        result["error"] = String("Could not write video data: ") + java_error;
        return result;
    }
    stream->call("flush");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        stream->call("close");
        result["error"] = String("Could not flush video data: ") + java_error;
        return result;
    }
    stream->call("close");
    java_error = get_java_exception(java_wrapper);
    if (!java_error.is_empty()) {
        result["error"] = String("Could not close video output stream: ") + java_error;
        return result;
    }

    result["ok"] = true;
    result["uri"] = get_java_object_string(uri);
    result["filename"] = filename;
    result["album"] = album;
    result["mime_type"] = "video/mp4";
    result["media_type"] = "video";
    return result;
#endif
}

} // namespace godot
