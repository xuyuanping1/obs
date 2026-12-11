#include "face-filter.hpp"

#include <graphics/graphics.h>
#include <graphics/matrix4.h>
#include <graphics/vec2.h>
#include <util/platform.h>

#include <algorithm>
#include <cmath>
#include <string>

struct face_filter {
    obs_source_t *source = nullptr;
    gs_effect_t *effect = nullptr;
    gs_eparam_t *image_param = nullptr;
    gs_eparam_t *smooth_param = nullptr;
    gs_eparam_t *slim_param = nullptr;
    gs_eparam_t *blur_param = nullptr;
    gs_eparam_t *face_center_param = nullptr;
    gs_eparam_t *face_radius_param = nullptr;
    gs_eparam_t *face_aspect_param = nullptr;
    gs_eparam_t *skin_bright_param = nullptr;
    gs_eparam_t *skin_warmth_param = nullptr;
    gs_eparam_t *eye_param = nullptr;
    gs_eparam_t *nose_param = nullptr;
    gs_eparam_t *chin_param = nullptr;
    gs_eparam_t *forehead_param = nullptr;
    gs_eparam_t *color_param = nullptr;
    gs_eparam_t *saturation_param = nullptr;
    gs_eparam_t *contrast_param = nullptr;
    float smooth = 0.35f;
    float slim = 0.20f;
    float blur = 0.35f;
    face_landmarks landmarks;
    float skin_bright = 0.0f;
    float skin_warmth = 0.0f;
    float eye = 0.0f;
    float nose = 0.0f;
    float chin = 0.0f;
    float forehead = 0.0f;
    float color = 0.0f;
    float saturation = 0.0f;
    float contrast = 0.0f;
};

static const char *face_filter_name(void *)
{
    return "人像美颜（Face Camera Beauty）";
}

static void *face_filter_create(obs_data_t *, obs_source_t *source)
{
    auto *filter = new face_filter;
    filter->source = source;

    char *effect_path = obs_module_file("obs-face-camera.effect");
    filter->effect = gs_effect_create_from_file(effect_path, nullptr);
    bfree(effect_path);
    if (filter->effect) {
        filter->image_param = gs_effect_get_param_by_name(filter->effect, "image");
        filter->smooth_param = gs_effect_get_param_by_name(filter->effect, "smooth_amount");
        filter->slim_param = gs_effect_get_param_by_name(filter->effect, "slim_amount");
        filter->blur_param = gs_effect_get_param_by_name(filter->effect, "background_blur");
        filter->face_center_param = gs_effect_get_param_by_name(filter->effect, "face_center");
        filter->face_radius_param = gs_effect_get_param_by_name(filter->effect, "face_radius");
        filter->face_aspect_param = gs_effect_get_param_by_name(filter->effect, "face_aspect");
        filter->skin_bright_param = gs_effect_get_param_by_name(filter->effect, "skin_bright");
        filter->skin_warmth_param = gs_effect_get_param_by_name(filter->effect, "skin_warmth");
        filter->eye_param = gs_effect_get_param_by_name(filter->effect, "eye_amount");
        filter->nose_param = gs_effect_get_param_by_name(filter->effect, "nose_amount");
        filter->chin_param = gs_effect_get_param_by_name(filter->effect, "chin_amount");
        filter->forehead_param = gs_effect_get_param_by_name(filter->effect, "forehead_amount");
        filter->color_param = gs_effect_get_param_by_name(filter->effect, "color_amount");
        filter->saturation_param = gs_effect_get_param_by_name(filter->effect, "saturation_amount");
        filter->contrast_param = gs_effect_get_param_by_name(filter->effect, "contrast_amount");
    }
    return filter;
}

static void face_filter_destroy(void *data)
{
    auto *filter = static_cast<face_filter *>(data);
    if (filter->effect)
        gs_effect_destroy(filter->effect);
    delete filter;
}

static void face_filter_update(void *data, obs_data_t *settings)
{
    auto *filter = static_cast<face_filter *>(data);
    filter->smooth = (float)obs_data_get_double(settings, "smooth");
    filter->slim = (float)obs_data_get_double(settings, "slim");
    filter->blur = (float)obs_data_get_double(settings, "blur");
    filter->landmarks.center_x = (float)obs_data_get_double(settings, "center_x");
    filter->landmarks.center_y = (float)obs_data_get_double(settings, "center_y");
    filter->landmarks.radius = (float)obs_data_get_double(settings, "radius");
    filter->landmarks.aspect = (float)obs_data_get_double(settings, "aspect");
    filter->skin_bright = (float)obs_data_get_double(settings, "skin_bright");
    filter->skin_warmth = (float)obs_data_get_double(settings, "skin_warmth");
    filter->eye = (float)obs_data_get_double(settings, "eye");
    filter->nose = (float)obs_data_get_double(settings, "nose");
    filter->chin = (float)obs_data_get_double(settings, "chin");
    filter->forehead = (float)obs_data_get_double(settings, "forehead");
    filter->color = (float)obs_data_get_double(settings, "color");
    filter->saturation = (float)obs_data_get_double(settings, "saturation");
    filter->contrast = (float)obs_data_get_double(settings, "contrast");
}

static obs_properties_t *face_filter_properties(void *)
{
    obs_properties_t *props = obs_properties_create();
    obs_properties_add_float_slider(props, "smooth", "磨皮", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(props, "slim", "瘦脸", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(props, "blur", "背景虚化", 0.0, 1.0, 0.01);

    obs_properties_t *skin = obs_properties_create();
    obs_properties_add_float_slider(skin, "skin_bright", "肤色亮度", -1.0, 1.0, 0.01);
    obs_properties_add_float_slider(skin, "skin_warmth", "肤色暖度", -1.0, 1.0, 0.01);
    obs_properties_add_group(props, "skin", "美肤", OBS_GROUP_NORMAL, skin);

    obs_properties_t *shape = obs_properties_create();
    obs_properties_add_float_slider(shape, "slim", "瘦脸", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(shape, "chin", "下巴", -1.0, 1.0, 0.01);
    obs_properties_add_float_slider(shape, "forehead", "额头", -1.0, 1.0, 0.01);
    obs_properties_add_float_slider(shape, "nose", "瘦鼻", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(shape, "eye", "大眼", 0.0, 1.0, 0.01);
    obs_properties_add_group(props, "shape", "美型", OBS_GROUP_NORMAL, shape);

    obs_properties_t *color = obs_properties_create();
    obs_properties_add_float_slider(color, "color", "曝光", -1.0, 1.0, 0.01);
    obs_properties_add_float_slider(color, "saturation", "饱和度", -1.0, 1.0, 0.01);
    obs_properties_add_float_slider(color, "contrast", "对比度", -1.0, 1.0, 0.01);
    obs_properties_add_group(props, "color", "调色", OBS_GROUP_NORMAL, color);

    obs_properties_t *face = obs_properties_create();
    obs_properties_add_float_slider(face, "center_x", "人脸中心 X", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(face, "center_y", "人脸中心 Y", 0.0, 1.0, 0.01);
    obs_properties_add_float_slider(face, "radius", "人脸范围", 0.08, 0.48, 0.01);
    obs_properties_add_float_slider(face, "aspect", "人脸比例", 0.7, 2.0, 0.01);
    obs_properties_add_group(props, "face_region", "人脸区域（手动）", OBS_GROUP_NORMAL, face);
    return props;
}

static void face_filter_defaults(obs_data_t *settings)
{
    obs_data_set_default_double(settings, "smooth", 0.60);
    obs_data_set_default_double(settings, "slim", 0.35);
    obs_data_set_default_double(settings, "blur", 0.55);
    obs_data_set_default_double(settings, "center_x", 0.50);
    obs_data_set_default_double(settings, "center_y", 0.42);
    obs_data_set_default_double(settings, "radius", 0.22);
    obs_data_set_default_double(settings, "aspect", 1.25);
    obs_data_set_default_double(settings, "skin_bright", 0.0);
    obs_data_set_default_double(settings, "skin_warmth", 0.0);
    obs_data_set_default_double(settings, "eye", 0.0);
    obs_data_set_default_double(settings, "nose", 0.0);
    obs_data_set_default_double(settings, "chin", 0.0);
    obs_data_set_default_double(settings, "forehead", 0.0);
    obs_data_set_default_double(settings, "color", 0.0);
    obs_data_set_default_double(settings, "saturation", 0.0);
    obs_data_set_default_double(settings, "contrast", 0.0);
}

static void face_filter_render(void *data, gs_effect_t *)
{
    auto *filter = static_cast<face_filter *>(data);
    if (!filter->effect) {
        obs_source_skip_video_filter(filter->source);
        return;
    }
    if (!obs_source_process_filter_begin(filter->source, GS_RGBA, OBS_ALLOW_DIRECT_RENDERING))
        return;

    gs_effect_set_float(filter->smooth_param, filter->smooth);
    gs_effect_set_float(filter->slim_param, filter->slim);
    gs_effect_set_float(filter->blur_param, filter->blur);
    struct vec2 center = {filter->landmarks.center_x, filter->landmarks.center_y};
    gs_effect_set_vec2(filter->face_center_param, &center);
    gs_effect_set_float(filter->face_radius_param, filter->landmarks.radius);
    gs_effect_set_float(filter->face_aspect_param, filter->landmarks.aspect);
    gs_effect_set_float(filter->skin_bright_param, filter->skin_bright);
    gs_effect_set_float(filter->skin_warmth_param, filter->skin_warmth);
    gs_effect_set_float(filter->eye_param, filter->eye);
    gs_effect_set_float(filter->nose_param, filter->nose);
    gs_effect_set_float(filter->chin_param, filter->chin);
    gs_effect_set_float(filter->forehead_param, filter->forehead);
    gs_effect_set_float(filter->color_param, filter->color);
    gs_effect_set_float(filter->saturation_param, filter->saturation);
    gs_effect_set_float(filter->contrast_param, filter->contrast);

    obs_source_process_filter_end(filter->source, filter->effect, 0, 0);
}

obs_source_info face_filter_info = {
    .id = "face_camera_beauty_filter",
    .type = OBS_SOURCE_TYPE_FILTER,
    .output_flags = OBS_SOURCE_VIDEO,
    .get_name = face_filter_name,
    .create = face_filter_create,
    .destroy = face_filter_destroy,
    .get_defaults = face_filter_defaults,
    .get_properties = face_filter_properties,
    .update = face_filter_update,
    .video_render = face_filter_render,
};
