#include "core/Logger.hpp"

#include <chrono>
#include <ctime>
#include <fstream>
#include <mutex>
#include <unordered_map>

namespace trainer::log {
namespace {

struct State {
    std::mutex mutex;
    Options options;
    std::ofstream file;
    std::uint64_t written = 0;
    bool active = false;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> limited;
};

State& state() {
    static State s;
    return s;
}

const char* levelName(Level l) {
    switch (l) {
    case Level::Debug: return "DEBUG";
    case Level::Info: return "INFO ";
    case Level::Warn: return "WARN ";
    case Level::Error: return "ERROR";
    default: return "?    ";
    }
}

void rotateLocked(State& s) {
    namespace fs = std::filesystem;
    s.file.close();
    std::error_code ec;
    const fs::path base = s.options.directory / s.options.fileName;
    for (int i = s.options.maxFiles - 1; i >= 1; --i) {
        fs::path from = i == 1 ? base : fs::path(base.string() + "." + std::to_string(i - 1));
        fs::path to = base.string() + "." + std::to_string(i);
        if (fs::exists(from, ec)) {
            fs::remove(to, ec);
            fs::rename(from, to, ec);
        }
    }
    s.file.open(base, std::ios::out | std::ios::trunc);
    s.written = 0;
}

} // namespace

void init(const Options& options) {
    State& s = state();
    std::lock_guard lock(s.mutex);
    s.options = options;
    if (s.options.maxFiles < 1) s.options.maxFiles = 1;
    std::error_code ec;
    std::filesystem::create_directories(options.directory, ec);
    const auto path = options.directory / options.fileName;
    s.written = std::filesystem::exists(path, ec) ? std::filesystem::file_size(path, ec) : 0;
    s.file.open(path, std::ios::out | std::ios::app);
    s.active = s.file.is_open();
}

void setLevel(Level level) {
    std::lock_guard lock(state().mutex);
    state().options.level = level;
}

Level parseLevel(std::string_view t, Level fallback) {
    if (t == "debug") return Level::Debug;
    if (t == "info") return Level::Info;
    if (t == "warn" || t == "warning") return Level::Warn;
    if (t == "error") return Level::Error;
    if (t == "off") return Level::Off;
    return fallback;
}

void shutdown() {
    State& s = state();
    std::lock_guard lock(s.mutex);
    if (s.file.is_open()) s.file.flush(), s.file.close();
    s.active = false;
}

void write(Level level, std::string_view message) {
    State& s = state();
    std::lock_guard lock(s.mutex);
    if (!s.active || level < s.options.level || level == Level::Off) return;
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &tt);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    std::string line = std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03} [{}] {}\n", tm.tm_year + 1900, tm.tm_mon + 1,
                                   tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, ms, levelName(level), message);
    if (s.written + line.size() > s.options.maxFileSizeBytes) rotateLocked(s);
    s.file << line;
    s.file.flush();
    s.written += line.size();
}

void writeLimited(Level level, std::string_view key, std::string_view message, std::uint32_t intervalMs) {
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        const auto now = std::chrono::steady_clock::now();
        auto [it, inserted] = s.limited.try_emplace(std::string(key), now);
        if (!inserted) {
            if (now - it->second < std::chrono::milliseconds(intervalMs)) return;
            it->second = now;
        }
    }
    write(level, message);
}

} // namespace trainer::log
