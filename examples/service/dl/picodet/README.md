# PicoDet Service Example

[中文版本](./README_CN.md)

This example demonstrates how to run and test the ESP-Brookesia **PicoDet** object-detection service. It loads an ESPDet-Pico model from the filesystem, runs inference on a test image on device, and prints the detected boxes. This example is inference-only — it does not touch the camera or the display; camera input and LCD output are handled by a separate I/O layer.

## 📑 Table of Contents

- [PicoDet Service Example](#picodet-service-example)
  - [📑 Table of Contents](#-table-of-contents)
  - [✨ Features](#-features)
  - [🚩 Getting Started](#-getting-started)
    - [Hardware Requirements](#hardware-requirements)
    - [Development Environment](#development-environment)
  - [🔨 How to Use](#-how-to-use)
  - [🚀 Quick Start](#-quick-start)
  - [📦 Model Package](#-model-package)
  - [🔍 Troubleshooting](#-troubleshooting)
  - [💬 Technical Support and Feedback](#-technical-support-and-feedback)

## ✨ Features

- 🧠 **Config-driven models**: Supports any ESPDet-Pico model via a `manifest.json` (input size, preprocess, strides, thresholds, labels) — adding a new model of this family needs no code change
- ♻️ **Resident model**: The model is loaded once on `Open` and reused across every `Detect` — never reloaded per frame
- 📂 **Filesystem-provided models**: The model package is read from the filesystem, not baked into flash — ready for on-device import or download later
- 🖼️ **Image in, boxes out**: Runs detection on a `.jpg`/`.jpeg`/`.bmp` file and returns boxes (category, label, score, coordinates)

## 🚩 Getting Started

### Hardware Requirements

This example runs the neural-network inference through the esp-dl backend on an **ESP32-P4**, **ESP32-S31**, or **ESP32-S3** development board with PSRAM.
### Development Environment

Please refer to the following documentation:

- [ESP-Brookesia Programming Guide - Versioning](https://docs.espressif.com/projects/esp-brookesia/en/latest/getting_started.html#getting-started-versioning)
- [ESP-Brookesia Programming Guide - Development Environment Setup](https://docs.espressif.com/projects/esp-brookesia/en/latest/getting_started.html#getting-started-dev-environment)

## 🔨 How to Use

Please refer to [ESP-Brookesia Programming Guide - How to Use Example Projects](https://docs.espressif.com/projects/esp-brookesia/en/latest/getting_started.html#getting-started-example-projects).

## 🚀 Quick Start

Build, flash and monitor the example (the LittleFS image containing the model and the test image is built and flashed automatically):

```bash
idf.py set-target esp32p4   # or esp32s31 / esp32s3, matching your board
idf.py build flash monitor
```

The example drives the service end-to-end: mount LittleFS → start `ServiceManager` → bind `PicoDet` → `Open` (load the model once) → `GetInfo` → `Detect` (run twice to show the model is reused) → `Close`.

On success you should see output similar to:

```
=== PicoDet Service Example ===
Mounted LittleFS at /littlefs
PicoDet service bound successfully
Model opened: {"opened":true,"width":224,"height":224,"labels":["cat"]}
Detected 1 box(es):
  - label='cat' category=0 score=0.87 box=[12, 34, 120, 210]
=== PicoDet Service Example Completed ===
```

## 📦 Model Package

A model is a directory on the filesystem holding the model file and its manifest:

```
littlefs/models/picodet_cat/
  ├─ model.espdl      # ESPDet-Pico model
  └─ manifest.json    # model parameters (see below)
```

The `manifest.json` fully describes the model so the same code serves any ESPDet-Pico model:

| Field | Description |
|-------|-------------|
| `model_file` | Model filename, relative to the model directory |
| `input.width` / `input.height` | Model input resolution |
| `preprocess.mean` / `preprocess.std` | Per-channel normalization in range `[0, 255]` |
| `preprocess.rgb_swap` | `true` if the model consumes BGR order |
| `preprocess.letterbox_color` | Padding color used by letterbox resize |
| `postprocess.score_thr` / `postprocess.nms_thr` / `postprocess.top_k` | Detection thresholds |
| `postprocess.strides` | Anchor-point stages: `[stride_y, stride_x, offset_y, offset_x]` |
| `labels` | Class names, index-aligned with the detected `category` |

The bundled model is `espdet_pico_224_224_cat` from [esp-dl/models/cat_detect](https://github.com/espressif/esp-dl/tree/master/models/cat_detect). To use a different model, drop its `.espdl` into a model directory and edit `manifest.json` — no code change is needed.

To try your own test image, replace `littlefs/test/cat.jpg` (or add a file) and update `IMAGE_PATH` in `main/main.cpp`.

## 🔍 Troubleshooting

**`Failed to mount LittleFS`**

Make sure the `littlefs_data` partition exists in `partitions.csv` and that the LittleFS image was flashed (it is flashed automatically by `idf.py flash`).

**`Open failed` / model file does not exist**

Confirm `littlefs/models/picodet_cat/` contains both `model.espdl` and `manifest.json`, and that `MODEL_DIR` in `main/main.cpp` points at it.

**`Unsupported image type`**

Only `.jpg`, `.jpeg` and `.bmp` are accepted. Convert your image accordingly.

**Crash during `Open`/`Detect` (`esp_task_stack_is_sane_cache_disabled` assert)**

Flash reads require a stack in internal RAM. The service already runs its filesystem access on a temporary internal-stack thread; if this assert still fires, raise `CONFIG_BROOKESIA_SERVICE_PICODET_FILE_IO_THREAD_STACK_SIZE` (menuconfig → *Brookesia Service: PicoDet*).

## 💬 Technical Support and Feedback

Please use the following channels for feedback:

- For technical questions, visit the [esp32.com](https://esp32.com/viewforum.php?f=52&sid=86e7d3b29eae6d591c965ec885874da6) forum
- For feature requests or bug reports, open a new [GitHub Issue](https://github.com/espressif/esp-brookesia/issues)

We will get back to you as soon as possible.
