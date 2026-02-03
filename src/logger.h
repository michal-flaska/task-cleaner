#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <ctime>

class Logger {
public:
	static void Init(const std::string& filepath) {
		std::lock_guard<std::mutex> lock(mutex_);
		file_.open(filepath, std::ios::app);
	}

	static void Info(const std::string& msg) { Log("INFO", msg); }
	static void Error(const std::string& msg) { Log("ERROR", msg); }

private:
	static void Log(const std::string& level, const std::string& msg) {
		std::lock_guard<std::mutex> lock(mutex_);
		if (!file_.is_open()) return;

		std::time_t now = std::time(nullptr);
		char timebuf[32];
		std::tm tm_buf;
		localtime_s(&tm_buf, &now);
		std::strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", &tm_buf);

		file_ << "[" << timebuf << "] [" << level << "] " << msg << "\n";
		file_.flush();
	}

	static inline std::ofstream file_;
	static inline std::mutex mutex_;
};
