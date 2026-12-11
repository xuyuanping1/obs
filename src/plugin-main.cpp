#include <obs-module.h>

#include "face-filter.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-face-camera", "en-US")

bool obs_module_load(void)
{
    obs_register_source(&face_filter_info);
    return true;
}

void obs_module_unload(void) {}
