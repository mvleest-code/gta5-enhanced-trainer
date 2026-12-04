#pragma once
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>

namespace trainer::log {

enum class Level : int { Debug = 0, Info = 1, Warn = 2, Error = 3, Off = 4 };

struct Options {
    std::filesystem::path directory;   // logs/ directory
    std::string fileName = "trainer.log";
    Level level = Level::Info;
    std::uint64_t maxFileSizeBytes = 5ull * 1024 * 1024;
    int maxFiles = 3;
};

// Thread-safe, rotating, local-only file logger. No network I/O.
void init(const Options& options);
void setLevel(Level level);
Level parseLevel(std::string_view text, Level fallback = Level::Info);
void shutdown();
void write(Level level, std::string_view message);

// Rate-limited write: the same key logs at most once per `intervalMs`.
void writeLimited(Level level, std::string_view key, std::string_view message, std::uint32_t intervalMs = 5000);

template <class... Args>
void debug(std::format_string<Args...> fmt, Args&&... args) { write(Level::Debug, std::format(fmt, std::forward<Args>(args)...)); }
template <class... Args>
void info(std::format_string<Args...> fmt, Args&&... args) { write(Level::Info, std::format(fmt, std::forward<Args>(args)...)); }
template <class... Args>
void warn(std::format_string<Args...> fmt, Args&&... args) { write(Level::Warn, std::format(fmt, std::forward<Args>(args)...)); }
template <class... Args>
void error(std::format_string<Args...> fmt, Args&&... args) { write(Level::Error, std::format(fmt, std::forward<Args>(args)...)); }

} // namespace trainer::log
