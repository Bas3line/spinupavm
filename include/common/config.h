#pragma once

#include <string>

namespace SpinUpVM {

struct Config {
    std::string app_name = "SpinUp VM";
    std::string app_version = "1.0.0";

    std::string vm_storage_dir = "vms";
    std::string iso_download_dir = "downloads";
    std::string config_file = "spinupavm.conf";

    int api_server_port = 8080;
    int websocket_port = 8081;

    bool enable_kvm = true;
    bool enable_networking = true;
    bool auto_start_api = false;

    int default_ram_mb = 2048;
    int default_storage_gb = 20;
    int default_cpu_cores = 2;

    int resource_monitor_interval_ms = 5000;
    int download_progress_update_ms = 1000;
};

extern Config g_config;

void loadConfig(const std::string& config_path = "");
void saveConfig(const std::string& config_path = "");

}