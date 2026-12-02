#include "register_types.h"
#include "gallery_bridge.h"

#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_gallery_bridge(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    ClassDB::register_class<GalleryBridge>();
}

void uninitialize_gallery_bridge(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT gallery_bridge_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization
) {
    GDExtensionBinding::InitObject init_obj(
        p_get_proc_address, p_library, r_initialization
    );
    init_obj.register_initializer(initialize_gallery_bridge);
    init_obj.register_terminator(uninitialize_gallery_bridge);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}