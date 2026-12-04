#include "game/Compatibility.hpp"

#include "game/ShvApi.hpp"

#include <algorithm>
#include <format>
#include <vector>

namespace trainer {

namespace {

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::string fileVersionOf(const std::wstring& path) {
    DWORD handle = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &handle);
    if (!size) return "unknown";
    std::vector<unsigned char> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return "unknown";
    VS_FIXEDFILEINFO* info = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &len) || !info) return "unknown";
    return std::format("{}.{}.{}.{}", HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
                       HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS));
}

} // namespace

std::string BuildInfo::summary() const {
    return std::format("{} {} (Script Hook V game version id {}{}){}", exeName, fileVersion, shvGameVersion,
                       shvGameVersion == -1 ? " = unknown" : "", testedBuild ? "" : " [untested build]");
}

BuildInfo detectBuild() {
    BuildInfo b;
    wchar_t buf[MAX_PATH * 2] = {};
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    std::wstring path(buf, n);
    const auto slash = path.find_last_of(L"\\/");
    std::wstring exe = slash == std::wstring::npos ? path : path.substr(slash + 1);
    b.exeName = narrow(exe);
    b.fileVersion = fileVersionOf(path);
    std::wstring lower = exe;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
    b.isEnhanced = lower == L"gta5_enhanced.exe";
    b.shvGameVersion = static_cast<int>(getGameVersion());
    b.testedBuild = std::any_of(std::begin(kTestedBuilds), std::end(kTestedBuilds),
                                [&](const char* t) { return *t && b.fileVersion == t; });
    b.supported = b.isEnhanced && b.shvGameVersion != kShvVersionUnknown;
    return b;
}

} // namespace trainer
