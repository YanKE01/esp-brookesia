# ESP-Brookesia PicoDet 服务

* [English Version](./README.md)

## 概述

`brookesia_service_picodet` 是基于 [esp-dl](https://github.com/espressif/esp-dl) ESPDet-Pico 模型的目标检测服务组件，提供模型加载、图片推理、帧流接入和检测结果事件发布能力。

主要特性：

- **配置化模型包**：模型以文件系统目录组织，目录中包含 `.espdl` 模型文件和描述输入尺寸、预处理参数、anchor-point strides、阈值及标签的 `manifest.json`。适配新的 ESPDet-Pico 模型时通常只需替换模型资源。
- **常驻模型生命周期**：模型在 `Open` 时加载，在 `Close` 时释放；`Detect` 和帧流推理复用已加载模型。`.espdl` 文件会一次性读入 RAM（优先 PSRAM），模型大小受可用内存限制。
- **缓存安全文件访问**：当调用方 worker 栈位于 PSRAM 时，模型加载和图片读取会在临时内部 RAM 栈线程上执行，以避免 flash cache 关闭期间访问 PSRAM 栈。
- **帧流处理节点**：本服务可订阅调用方指定的帧事件，对帧执行检测并绘制结果；帧源生命周期由调用方管理，LCD 输出由 Display 服务管理。

## 服务函数

| 函数 | 参数 | 返回 | 说明 |
|------|------|------|------|
| `Open` | `Config` 对象：`{ model_dir, score_thr?, nms_thr? }` | `Info` 对象 | 从文件系统加载模型，并可选择覆盖 manifest 中的阈值 |
| `Detect` | `ImagePath` 字符串（`.jpg`/`.jpeg`/`.bmp`） | 目标框数组 `{category, label, score, box[4]}` | 对一张图片文件执行推理 |
| `Close` | — | — | 卸载模型并回收内存 |
| `GetInfo` | — | `Info` 对象 `{opened, width, height, labels}` | 查询加载状态 |
| `Attach` | `Config` 对象：`{ frame_source?, frame_event?, display_output?, detect_every_n_frames? }`（均可选，默认 `VideoEncoder0`/`StreamSinkFrameReady`） | — | 将已加载模型接入指定帧事件；配置 `display_output` 时通过 Display 输出绘制后的帧，否则仅发布检测事件 |
| `Detach` | — | — | 解除帧事件订阅和显示输出绑定（幂等） |

**事件**

| 事件 | 内容 | 说明 |
|------|------|------|
| `DetectionUpdated` | `Boxes` 数组 | 接入期间每次推理后发布，携带最新检测框 |

服务注册为单实例，名为 `PicoDet`。

### 帧流接入

PicoDet 与 Video/Display 组件之间没有编译期依赖。`Attach` 通过 `frame_source` 和 `frame_event` 按名称订阅帧事件，事件需提供以下内容：

- `Frame`：RawBuffer 类型的帧数据。
- 帧几何信息：`SinkInfo` 对象（`{format, width, height}`）。`SinkInfo.format` 支持 RGB565 和 RGB888。

配置 `display_output` 后，PicoDet 会调用 Display 服务的 `PresentFrame` 函数输出绘制后的帧。帧格式需与目标 Display 输出的像素格式一致。该路径为同步串行处理，推理耗时会影响管线帧率；可通过 `detect_every_n_frames` 调整推理频率。

摄像头场景下，调用方应以 `enable_stream_mode: true` 打开 `VideoEncoder0`。当 PicoDet 负责显示输出时，不应同时启用 Video 服务自身的显示预览输出。

### 模型部署

服务仅接收文件系统路径，不负责模型包的生成、下载或安装。常见部署方式如下：

- **预置**：将 `<model_dir>/{model.espdl, manifest.json}` 打包到文件系统镜像（LittleFS/SD）。
- **运行时下载**：通过 HTTP 服务将两个文件下载到任意可写路径。HTTP 服务的 `Request` 函数支持 `download_path` 并可直接写入文件；下载完成后将目录路径传给 `Open`。

## 如何使用

### 环境要求

推理在 ESP 平台上使用 esp-dl 后端。PC 构建下本组件编译为 stub，返回 "unsupported"。

请参考以下文档：

- [ESP-Brookesia 编程指南 - 版本说明](https://docs.espressif.com/projects/esp-brookesia/zh_CN/latest/getting_started.html#getting-started-versioning)
- [ESP-Brookesia 编程指南 - 开发环境搭建](https://docs.espressif.com/projects/esp-brookesia/zh_CN/latest/getting_started.html#getting-started-dev-environment)

### 示例

完整示例请参考 [examples/service/dl/picodet](../../../examples/service/dl/picodet)，该示例演示了 LittleFS 模型包加载和图片推理流程。
