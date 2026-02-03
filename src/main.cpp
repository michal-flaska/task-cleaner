#include "config-loader.h"
#include "process-monitor.h"
#include "logger.h"
#include <windows.h>
#include <thread>
#include <chrono>

static constexpr const wchar_t* STARTUP_KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static constexpr const wchar_t* STARTUP_NAME = L"TaskCleaner";

std::wstring GetExePath() {
	wchar_t path[MAX_PATH];
	DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH);
	if (len == 0 || len == MAX_PATH) {
		throw std::runtime_error("Failed to get executable path");
	}
	return std::wstring(path, len);
}

std::wstring GetExeDirectory() {
	std::wstring exePath = GetExePath();
	size_t lastSlash = exePath.find_last_of(L'\\');
	if (lastSlash == std::wstring::npos) {
		throw std::runtime_error("Failed to determine exe directory");
	}
	return exePath.substr(0, lastSlash + 1);
}

bool IsRegisteredInStartup() {
	HKEY hKey;
	DWORD disposition;
	LONG result = RegCreateKeyExW(
		HKEY_LOCAL_MACHINE, STARTUP_KEY, 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_READ, NULL, &hKey, &disposition
	);

	if (result != ERROR_SUCCESS) {
		return false;
	}

	wchar_t value[MAX_PATH];
	DWORD size = sizeof(value);
	bool exists = RegQueryValueExW(hKey, STARTUP_NAME, NULL, NULL, (LPBYTE)value, &size) == ERROR_SUCCESS;
	RegCloseKey(hKey);
	return exists;
}

void RegisterStartup() {
	std::wstring exePath = GetExePath();

	HKEY hKey;
	DWORD disposition;
	LONG result = RegCreateKeyExW(
		HKEY_LOCAL_MACHINE, STARTUP_KEY, 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, &disposition
	);

	if (result != ERROR_SUCCESS) {
		Logger::Error("Failed to open/create startup registry key, error: " + std::to_string(result));
		return;
	}

	result = RegSetValueExW(
		hKey, STARTUP_NAME, 0, REG_SZ,
		(LPBYTE)exePath.c_str(),
		(DWORD)(exePath.size() + 1) * sizeof(wchar_t)
	);
	RegCloseKey(hKey);

	if (result == ERROR_SUCCESS) {
		Logger::Info("Registered in startup: " + std::string(exePath.begin(), exePath.end()));
	}
	else {
		Logger::Error("RegSetValueExW failed, error: " + std::to_string(result));
	}
}

void HideConsoleWindow() {
	HWND hwnd = GetConsoleWindow();
	if (hwnd) {
		ShowWindow(hwnd, SW_HIDE);
	}
}

int main() {
	HideConsoleWindow();

	// All paths are relative to where the exe lives, not CWD
	std::wstring exeDir = GetExeDirectory();
	std::string logPath = std::string(exeDir.begin(), exeDir.end()) + "task-cleaner.log";
	std::string configPath = std::string(exeDir.begin(), exeDir.end()) + "config.json";

	Logger::Init(logPath);
	Logger::Info("Task Cleaner started");

	if (!IsRegisteredInStartup()) {
		RegisterStartup();
	}

	try {
		Config config = ConfigLoader::Load(configPath);

		if (config.check_interval_ms < 100) {
			config.check_interval_ms = 100;
			Logger::Info("check_interval_ms was too low, clamped to 100ms");
		}

		Logger::Info("Monitoring " + std::to_string(config.processes.size()) + " processes, interval: " + std::to_string(config.check_interval_ms) + "ms");

		ProcessMonitor monitor(config.processes);

		while (true) {
			monitor.ScanAndKill();
			std::this_thread::sleep_for(std::chrono::milliseconds(config.check_interval_ms));
		}
	}
	catch (const std::exception& e) {
		Logger::Error(std::string("Fatal: ") + e.what());
		MessageBoxA(NULL, e.what(), "Task Cleaner Error", MB_ICONERROR);
		return 1;
	}

	return 0;
}
