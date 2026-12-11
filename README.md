# OBS Face Camera

OBS filter plugin for Windows and macOS. Add **Face Camera Beauty** as a filter to a camera source, then start OBS Virtual Camera. The virtual camera receives the filtered OBS program output.

The first release is dependency free and runs on the OBS graphics backend. It provides:

- skin smoothing (multi-sample softening limited to the configured face region)
- face slimming (a subtle radial warp)
- background blur (multi-sample blur outside the configured face region)
- adjustable face center, radius, and aspect ratio
- face-shape controls for eye enlargement, nose slimming, chin, and forehead
- skin brightness/warmth and exposure, saturation, and contrast controls

The face region is intentionally explicit in this MVP. A landmark provider can be added behind the same shader parameters later (MediaPipe, Vision, or another detector) without changing the OBS integration.

The MediaPipe integration boundary is documented in [docs/MEDIAPIPE_INTEGRATION.md](docs/MEDIAPIPE_INTEGRATION.md). Until the pinned runtime and model are packaged, the plugin safely falls back to the manual face region.

The current controls are the first rendering layer for the broader feature set:
makeup and stickers will use the same face-region/landmark coordinates, while
body reshaping and background replacement will use a person-segmentation mask.

## Build

Install OBS Studio development headers and CMake.

The plugin itself does not create a second camera driver. OBS Studio's built-in
Virtual Camera publishes the filtered program output to Windows and macOS, so
the plugin only needs to be installed into the matching OBS plugin/data
directories.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/obs
cmake --build build --config Release
cmake --install build --prefix /path/to/obs
```

On macOS, build an arm64/x86_64 universal binary if the installed OBS is universal. On Windows, use the same architecture and runtime as OBS (normally x64, MSVC).

This repository's MVP uses a manually positioned face ellipse. That keeps the
plugin dependency free and makes it usable immediately, but it does not claim
to track a moving face. For automatic tracking, implement a landmark provider
that updates `center_x`, `center_y`, `radius`, and `aspect` each video frame;
the rendering path and controls are already separated for that extension.

## Use

1. Add a Video Capture Device source.
2. Add the **Face Camera Beauty** filter.
3. Adjust the face region sliders so the ellipse covers the subject's face.
4. Start **Start Virtual Camera** in OBS.

For production use, the next layer should replace the manual ellipse with tracked landmarks and add a segmentation mask for hair/shoulders. The shader and filter interface already expose the needed mask boundary.
