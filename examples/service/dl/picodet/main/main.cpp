/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string>
#define BROOKESIA_LOG_TAG "Main"
#include "esp_err.h"
#include "esp_littlefs.h"
#include "boost/json.hpp"
#include "brookesia/lib_utils.hpp"
#include "brookesia/service_manager.hpp"
#include "brookesia/service_helper/dl/picodet.hpp"

using namespace esp_brookesia;
using PicoDetHelper = service::helper::PicoDet;

namespace {

constexpr const char *LITTLEFS_BASE_PATH = "/littlefs";
constexpr const char *LITTLEFS_LABEL = "littlefs_data";
constexpr const char *MODEL_DIR = "/littlefs/models/picodet_cat";
constexpr const char *IMAGE_PATH = "/littlefs/test/cat.jpg";

bool mount_littlefs()
{
    esp_vfs_littlefs_conf_t conf = {};
    conf.base_path = LITTLEFS_BASE_PATH;
    conf.partition_label = LITTLEFS_LABEL;
    conf.format_if_mount_failed = false;
    conf.dont_mount = false;

    esp_err_t err = esp_vfs_littlefs_register(&conf);
    if (err != ESP_OK) {
        BROOKESIA_LOGE("Failed to mount LittleFS ('%1%'): %2%", LITTLEFS_LABEL, esp_err_to_name(err));
        return false;
    }
    BROOKESIA_LOGI("Mounted LittleFS at %1%", LITTLEFS_BASE_PATH);
    return true;
}

void print_boxes(const boost::json::array &boxes)
{
    BROOKESIA_LOGI("Detected %1% box(es):", boxes.size());
    for (const auto &value : boxes) {
        const auto &obj = value.as_object();
        const auto &box = obj.at("box").as_array();
        BROOKESIA_LOGI(
            "  - label='%1%' category=%2% score=%3% box=[%4%, %5%, %6%, %7%]",
            std::string(obj.at("label").as_string()),
            static_cast<int>(obj.at("category").as_int64()),
            obj.at("score").as_double(),
            static_cast<int>(box.at(0).as_int64()),
            static_cast<int>(box.at(1).as_int64()),
            static_cast<int>(box.at(2).as_int64()),
            static_cast<int>(box.at(3).as_int64())
        );
    }
}

} // namespace

extern "C" void app_main(void)
{
    BROOKESIA_LOGI("\n\n=== PicoDet Service Example ===\n");

    BROOKESIA_CHECK_FALSE_EXIT(mount_littlefs(), "Failed to mount LittleFS");

    auto &service_manager = service::ServiceManager::get_instance();
    BROOKESIA_CHECK_FALSE_EXIT(service_manager.init(), "Failed to initialize ServiceManager");
    BROOKESIA_CHECK_FALSE_EXIT(service_manager.start(), "Failed to start ServiceManager");
    lib_utils::FunctionGuard shutdown_guard([&service_manager]() {
        BROOKESIA_LOGI("Shutting down ServiceManager...");
        service_manager.deinit();
    });

    BROOKESIA_CHECK_FALSE_EXIT(PicoDetHelper::is_available(), "PicoDet service is not available");
    auto binding = service_manager.bind(PicoDetHelper::get_name().data());
    BROOKESIA_CHECK_FALSE_EXIT(binding.is_valid(), "Failed to bind PicoDet service");
    BROOKESIA_LOGI("PicoDet service bound successfully");

    BROOKESIA_LOGI("\n\n--- Step 1: Open model from %1% ---\n", MODEL_DIR);
    boost::json::object open_config;
    open_config["model_dir"] = MODEL_DIR;
    auto open_result = PicoDetHelper::call_function_sync<boost::json::object>(
                           PicoDetHelper::FunctionId::Open, open_config
                       );
    BROOKESIA_CHECK_FALSE_EXIT(open_result, "Open failed: %1%", open_result.error());
    BROOKESIA_LOGI("Model opened: %1%", boost::json::serialize(open_result.value()));

    BROOKESIA_LOGI("\n\n--- Step 2: GetInfo ---\n");
    auto info_result = PicoDetHelper::call_function_sync<boost::json::object>(
                           PicoDetHelper::FunctionId::GetInfo
                       );
    BROOKESIA_CHECK_FALSE_EXIT(info_result, "GetInfo failed: %1%", info_result.error());
    BROOKESIA_LOGI("Info: %1%", boost::json::serialize(info_result.value()));

    BROOKESIA_LOGI("\n\n--- Step 3: Detect on %1% ---\n", IMAGE_PATH);
    auto detect_result = PicoDetHelper::call_function_sync<boost::json::array>(
                             PicoDetHelper::FunctionId::Detect, std::string(IMAGE_PATH)
                         );
    BROOKESIA_CHECK_FALSE_EXIT(detect_result, "Detect failed: %1%", detect_result.error());
    print_boxes(detect_result.value());

    BROOKESIA_LOGI("\n\n--- Step 4: Detect again (model reused) ---\n");
    auto detect_result_2 = PicoDetHelper::call_function_sync<boost::json::array>(
                               PicoDetHelper::FunctionId::Detect, std::string(IMAGE_PATH)
                           );
    BROOKESIA_CHECK_FALSE_EXIT(detect_result_2, "Second Detect failed: %1%", detect_result_2.error());
    print_boxes(detect_result_2.value());

    BROOKESIA_LOGI("\n\n--- Step 5: Close ---\n");
    auto close_result = PicoDetHelper::call_function_sync(PicoDetHelper::FunctionId::Close);
    BROOKESIA_CHECK_FALSE_EXIT(close_result, "Close failed: %1%", close_result.error());

    BROOKESIA_LOGI("\n\n=== PicoDet Service Example Completed ===\n");
}
