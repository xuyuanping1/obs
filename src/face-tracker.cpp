#include "face-tracker.hpp"

bool face_tracker::initialize(const char *) { return false; }

bool face_tracker::process_rgba(const uint8_t *, int, int, face_landmarks &result)
{
    result.detected = false;
    return false;
}

void face_tracker::shutdown() {}
