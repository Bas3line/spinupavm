#include "common/config.h"
#include <fstream>
#include <iostream>

namespace SpinUpVM {

Config g_config;

void loadConfig(const std::string& config_path) {
    std::string path = config_path.empty() ? g_config.config_file : config_path;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Config file not found, using defaults: " << path << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        size_t pos = line.find('=');
        if (pos == std::string::npos) continue;

        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);

        if (key == "vm_storage_dir") {
            g_config.vm_storage_dir = value;
        } else if (key == "iso_download_dir") {
            g_config.iso_download_dir = value;
        } else if (key == "api_server_port") {
            g_config.api_server_port = std::stoi(value);
        } else if (key == "enable_kvm") {
            g_config.enable_kvm = (value == "true" || value == "1");
        } else if (key == "default_ram_mb") {
            g_config.default_ram_mb = std::stoi(value);
        } else if (key == "default_storage_gb") {
            g_config.default_storage_gb = std::stoi(value);
        } else if (key == "default_cpu_cores") {
            g_config.default_cpu_cores = std::stoi(value);
        }
    }

    std::cout << "Configuration loaded from: " << path << std::endl;
}

void saveConfig(const std::string& config_path) {
    std::string path = config_path.empty() ? g_config.config_file : config_path;

    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to save config to: " << path << std::endl;
        return;
    }

    file << "# SpinUp VM Configuration\n";
    file << "vm_storage_dir=" << g_config.vm_storage_dir << "\n";
    file << "iso_download_dir=" << g_config.iso_download_dir << "\n";
    file << "api_server_port=" << g_config.api_server_port << "\n";
    file << "enable_kvm=" << (g_config.enable_kvm ? "true" : "false") << "\n";
    file << "default_ram_mb=" << g_config.default_ram_mb << "\n";
    file << "default_storage_gb=" << g_config.default_storage_gb << "\n";
    file << "default_cpu_cores=" << g_config.default_cpu_cores << "\n";

    std::cout << "Configuration saved to: " << path << std::endl;
}

}