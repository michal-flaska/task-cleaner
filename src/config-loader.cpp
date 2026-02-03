#include "config-loader.h"
#include "../libs/json.hpp"
#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

Config ConfigLoader::Load(const std::string& filepath) {
	std::ifstream file(filepath);
	if (!file.is_open()) {
		throw std::runtime_error("Failed to open config file: " + filepath);
	}

	json j;
	file >> j;

	if (!j.contains("processes") || !j["processes"].is_array()) {
		throw std::runtime_error("Config missing 'processes' array");
	}
	if (!j.contains("check_interval_ms") || !j["check_interval_ms"].is_number_integer()) {
		throw std::runtime_error("Config missing 'check_interval_ms'");
	}

	Config config;
	config.processes = j["processes"].get<std::vector<std::string>>();
	config.check_interval_ms = j["check_interval_ms"].get<int>();

	return config;
}
