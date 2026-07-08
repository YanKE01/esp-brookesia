# PicoDet 服务示例

[English Version](./README.md)

本示例演示了如何运行和测试 ESP-Brookesia 的 **PicoDet** 目标检测服务。它从文件系统加载 ESPDet-Pico 模型，在设备上对一张测试图片进行推理，并打印检测到的目标框。本示例仅包含推理部分，不涉及摄像头与显示；摄像头输入与 LCD 输出由独立的 I/O 层负责。

## 📑 目录

- [PicoDet 服务示例](#picodet-服务示例)
  - [📑 目录](#-目录)
  - [✨ 功能特性](#-功能特性)
  - [🚩 快速入门](#-快速入门)
    - [硬件要求](#硬件要求)
    - [开发环境](#开发环境)
  - [🔨 如何使用](#-如何使用)
  - [🚀 快速体验](#-快速体验)
  - [📦 模型包](#-模型包)
  - [🔍 故障排除](#-故障排除)
  - [💬 技术支持与反馈](#-技术支持与反馈)

## ✨ 功能特性

- 🧠 **配置驱动模型**：通过 `manifest.json`（输入尺寸、预处理、strides、阈值、标签）支持任意 ESPDet-Pico 模型，新增同类模型无需改动代码
- ♻️ **模型常驻**：模型在 `Open` 时加载一次，之后每次 `Detect` 复用，绝不逐帧重载
- 📂 **模型由文件系统提供**：模型包从文件系统读取，不固化在 flash 中，为后续设备端导入或在线下载预留空间
- 🖼️ **图像进、框出**：对 `.jpg`/`.jpeg`/`.bmp` 文件进行检测，返回目标框（类别、标签、置信度、坐标）

## 🚩 快速入门

### 硬件要求

本示例通过 esp-dl 后端运行神经网络推理，可使用带 PSRAM 的 **ESP32-P4**、**ESP32-S31** 或 **ESP32-S3** 开发板。

### 开发环境

请参考以下文档：

- [ESP-Brookesia 编程指南 - 版本说明](https://docs.espressif.com/projects/esp-brookesia/zh_CN/latest/getting_started.html#getting-started-versioning)
- [ESP-Brookesia 编程指南 - 开发环境搭建](https://docs.espressif.com/projects/esp-brookesia/zh_CN/latest/getting_started.html#getting-started-dev-environment)

## 🔨 如何使用

请参考 [ESP-Brookesia 编程指南 - 如何使用示例工程](https://docs.espressif.com/projects/esp-brookesia/zh_CN/latest/getting_started.html#getting-started-example-projects)。

## 🚀 快速体验

编译、烧录并监视示例（包含模型与测试图片的 LittleFS 镜像会被自动构建并烧录）：

```bash
idf.py set-target esp32p4   # 或按板子选择 esp32s31 / esp32s3
idf.py build flash monitor
```

示例会端到端地驱动服务：挂载 LittleFS → 启动 `ServiceManager` → 绑定 `PicoDet` → `Open`（加载模型一次）→ `GetInfo` → `Detect`（运行两次以展示模型被复用）→ `Close`。

成功时可看到类似输出：

```
=== PicoDet Service Example ===
Mounted LittleFS at /littlefs
PicoDet service bound successfully
Model opened: {"opened":true,"width":224,"height":224,"labels":["cat"]}
Detected 1 box(es):
  - label='cat' category=0 score=0.87 box=[12, 34, 120, 210]
=== PicoDet Service Example Completed ===
```

## 📦 模型包

一个模型就是文件系统上的一个目录，包含模型文件及其清单：

```
littlefs/models/picodet_cat/
  ├─ model.espdl      # ESPDet-Pico 模型
  └─ manifest.json    # 模型参数（见下表）
```

`manifest.json` 完整描述了模型，因此同一份代码可服务任意 ESPDet-Pico 模型：

| 字段 | 说明 |
|------|------|
| `model_file` | 模型文件名，相对模型目录 |
| `input.width` / `input.height` | 模型输入分辨率 |
| `preprocess.mean` / `preprocess.std` | 各通道归一化参数，范围 `[0, 255]` |
| `preprocess.rgb_swap` | 模型使用 BGR 顺序时为 `true` |
| `preprocess.letterbox_color` | letterbox 缩放使用的填充色 |
| `postprocess.score_thr` / `postprocess.nms_thr` / `postprocess.top_k` | 检测阈值 |
| `postprocess.strides` | anchor-point 各 stage：`[stride_y, stride_x, offset_y, offset_x]` |
| `labels` | 类别名称，与检测结果的 `category` 索引对齐 |

内置模型为 [esp-dl/models/cat_detect](https://github.com/espressif/esp-dl/tree/master/models/cat_detect) 中的 `espdet_pico_224_224_cat`。若要更换模型，只需把新的 `.espdl` 放入模型目录并修改 `manifest.json`，无需改动代码。

若要使用自己的测试图片，替换 `littlefs/test/cat.jpg`（或新增文件），并更新 `main/main.cpp` 中的 `IMAGE_PATH`。

## 🔍 故障排除

**`Failed to mount LittleFS`**

确认 `partitions.csv` 中存在 `littlefs_data` 分区，且 LittleFS 镜像已烧录（`idf.py flash` 会自动烧录）。

**`Open failed` / 模型文件不存在**

确认 `littlefs/models/picodet_cat/` 同时包含 `model.espdl` 与 `manifest.json`，且 `main/main.cpp` 中的 `MODEL_DIR` 指向该目录。

**`Unsupported image type`**

仅支持 `.jpg`、`.jpeg`、`.bmp`，请相应转换图片格式。

**`Open`/`Detect` 时崩溃（`esp_task_stack_is_sane_cache_disabled` 断言）**

读 flash 要求栈位于内部 RAM。服务已将文件系统访问放到临时内部栈线程上执行；若该断言仍触发，请调大 `CONFIG_BROOKESIA_SERVICE_PICODET_FILE_IO_THREAD_STACK_SIZE`（menuconfig → *Brookesia Service: PicoDet*）。

## 💬 技术支持与反馈

请通过以下渠道进行反馈：

- 有关技术问题，请访问 [esp32.com](https://esp32.com/viewforum.php?f=52&sid=86e7d3b29eae6d591c965ec885874da6) 论坛
- 有关功能请求或错误报告，请创建新的 [GitHub 问题](https://github.com/espressif/esp-brookesia/issues)

我们会尽快回复。
