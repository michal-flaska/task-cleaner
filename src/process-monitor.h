#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <unordered_set>

class ProcessMonitor {
public:
	explicit ProcessMonitor(const std::vector<std::string>& process_names);
	void ScanAndKill();

private:
	std::unordered_set<std::string> target_processes_;

	void KillProcess(DWORD process_id, const std::string& name);

	static std::string ToLower(const std::string& str);
};
