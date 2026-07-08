# ESP-Brookesia PicoDet Service

* [中文版本](./README_CN.md)

## Overview

`brookesia_service_picodet` is an object-detection service component based on [esp-dl](https://github.com/espressif/esp-dl) ESPDet-Pico models. It provides model loading, image inference, frame-stream attachment, and detection-result events.

Key characteristics:

- **Configurable model package**: a model is represented by a filesystem directory containing the `.espdl` model file and a `manifest.json` that describes input size, preprocessing parameters, anchor-point strides, thresholds, and labels. Supporting another ESPDet-Pico model usually only requires replacing model assets.
- **Resident model lifecycle**: the model is loaded by `Open` and released by `Close`; `Detect` and frame-stream inference reuse the loaded model. The `.espdl` file is read into RAM in full (PSRAM preferred), so the supported model size is bounded by available memory.
- **Cache-safe file access**: when the calling worker stack is in PSRAM, model loading and image reads run on a temporary internal-RAM-stack thread to avoid PSRAM stack access while flash cache is disabled.
- **Frame-stream processing node**: the service can subscribe to a caller-selected frame event, run detection on incoming frames, and draw results. The caller owns the frame source lifecycle, and the Display service owns LCD outputs.

## Service Functions

| Function | Parameters | Returns | Description |
|----------|------------|---------|-------------|
| `Open` | `Config` object: `{ model_dir, score_thr?, nms_thr? }` | `Info` object | Load a model from the filesystem and optionally override manifest thresholds |
| `Detect` | `ImagePath` string (`.jpg`/`.jpeg`/`.bmp`) | Array of boxes `{category, label, score, box[4]}` | Run inference on one image file |
| `Close` | — | — | Unload the model and reclaim memory |
| `GetInfo` | — | `Info` object `{opened, width, height, labels}` | Query loaded state |
| `Attach` | `Config` object: `{ frame_source?, frame_event?, display_output?, detect_every_n_frames? }` (all optional; defaults `VideoEncoder0`/`StreamSinkFrameReady`) | — | Attach the loaded model to a frame event; with `display_output`, present annotated frames through Display, otherwise publish detection events only |
| `Detach` | — | — | Remove the frame-event subscription and display-output binding (idempotent) |

**Events**

| Event | Items | Description |
|-------|-------|-------------|
| `DetectionUpdated` | `Boxes` array | Published after each inference while attached, with the fresh boxes |

The service registers as a single instance named `PicoDet`.

### Frame-Stream Attachment

PicoDet has no build-time dependency on the video or display components. `Attach` subscribes to a frame event by the `frame_source` and `frame_event` names. The event must provide:

- `Frame`: frame data as a RawBuffer item.
- Frame geometry: a `SinkInfo` object (`{format, width, height}`). `SinkInfo.format` supports RGB565 and RGB888.

When `display_output` is configured, PicoDet calls the Display service `PresentFrame` function with the annotated frame. The frame format must match the target Display output pixel format. This path is synchronous and serial, so inference latency affects the pipeline frame rate; `detect_every_n_frames` can be used to reduce inference frequency.

For camera input, the caller should open `VideoEncoder0` with `enable_stream_mode: true`. When PicoDet presents frames, the video service's built-in display preview should not be enabled at the same time.

### Model Deployment

The service accepts only a filesystem path and does not manage model generation, download, or installation. Common deployment methods include:

- **Pre-provisioned**: include `<model_dir>/{model.espdl, manifest.json}` in a filesystem image (LittleFS/SD).
- **Downloaded at runtime**: use the HTTP service to fetch both files to any writable filesystem path. Its `Request` function supports `download_path` and can write directly to a file. After the download completes, pass the containing directory to `Open`.

## How to Use

### Environment Requirements

Inference uses the esp-dl backend on ESP platforms. On PC builds the component compiles as a stub that reports "unsupported".

Please refer to the following documentation:

- [ESP-Brookesia Programming Guide - Versioning](https://docs.espressif.com/projects/esp-brookesia/en/latest/getting_started.html#getting-started-versioning)
- [ESP-Brookesia Programming Guide - Development Environment Setup](https://docs.espressif.com/projects/esp-brookesia/en/latest/getting_started.html#getting-started-dev-environment)

### Example

See [examples/service/dl/picodet](../../../examples/service/dl/picodet) for a complete example that loads a LittleFS model package and runs image inference.
