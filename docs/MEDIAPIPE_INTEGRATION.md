# MediaPipe integration boundary

The OBS filter now uses a `face_landmarks` value as its face mask input. The
`face_tracker` class is the runtime boundary for MediaPipe Face Landmarker.

The production implementation must:

1. Load an authorized Face Landmarker model from the plugin data directory.
2. Convert the OBS frame to the model's RGBA/RGB input format.
3. Run video-mode inference on a worker thread.
4. Smooth the detected landmarks and publish the face center, radius, and
   aspect ratio to the render thread.
5. Fall back to the manual region when no face is detected.

MediaPipe Tasks C++ is built from source rather than linked as a small system
library. The Windows and macOS workflows therefore need a pinned Bazel build,
the model artifact, and a platform-specific cache before enabling this runtime
by default.
