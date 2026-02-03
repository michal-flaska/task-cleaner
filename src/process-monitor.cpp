#include "process-monitor.h"
#include "logger.h"
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>

ProcessMonitor::ProcessMonitor(const std::vector<std::string>& process_names) {
	for (const auto& name : process_names) {
		target_processes_.insert(ToLower(name));
	}
}

void ProcessMonitor::ScanAndKill() {
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot == INVALID_HANDLE_VALUE) {
		Logger::Error("CreateToolhelp32Snapshot failed, error: " + std::to_string(GetLastError()));
		return;
	}

	PROCESSENTRY32W pe32;
	pe32.dwSize = sizeof(PROCESSENTRY32W);

	if (Process32FirstW(snapshot, &pe32)) {
		do {
			// Convert wchar_t[] to narrow string for comparison
			std::string proc_name = std::string(
				pe32.szExeFile,
				pe32.szExeFile + wcslen(pe32.szExeFile)
			);
			proc_name = ToLower(proc_name);

			if (target_processes_.count(proc_name) > 0) {
				KillProcess(pe32.th32ProcessID, proc_name);
			}
		} while (Process32NextW(snapshot, &pe32));
	}

	CloseHandle(snapshot);
}

void ProcessMonitor::KillProcess(DWORD process_id, const std::string& name) {
	HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, process_id);
	if (hProcess == NULL) {
		Logger::Error("OpenProcess failed for " + name + " (PID: " + std::to_string(process_id) + "), error: " + std::to_string(GetLastError()));
		return;
	}

	if (TerminateProcess(hProcess, 0)) {
		Logger::Info("Killed: " + name + " (PID: " + std::to_string(process_id) + ")");
	}
	else {
		Logger::Error("TerminateProcess failed for " + name + " (PID: " + std::to_string(process_id) + "), error: " + std::to_string(GetLastError()));
	}

	CloseHandle(hProcess);
}

std::string ProcessMonitor::ToLower(const std::string& str) {
	std::string result = str;
	std::transform(result.begin(), result.end(), result.begin(), ::tolower);
	return result;
}
