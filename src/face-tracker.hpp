#pragma once

#include <cstdint>

struct face_landmarks {
    bool detected = false;
    float center_x = 0.5f;
    float center_y = 0.42f;
    float radius = 0.22f;
    float aspect = 1.25f;
};

// Runtime boundary for MediaPipe Face Landmarker. The current fallback keeps
// the filter usable when the model/runtime is unavailable; the implementation
// can be replaced without changing OBS or shader code.
class face_tracker {
public:
    bool initialize(const char *model_path);
    bool process_rgba(const uint8_t *rgba, int width, int height, face_landmarks &result);
    void shutdown();
};
