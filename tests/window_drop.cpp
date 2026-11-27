#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <cstring>
#include <filesystem>
#include <stdexcept>

// Exercise GLFW's normal Windows drop handler in the test's own hidden window.
void dropTestImage(void* window, const std::filesystem::path& path) {
    const auto& name = path.native();
    const auto bytes = sizeof(DROPFILES) + (name.size() + 2) * sizeof(wchar_t);
    const HGLOBAL memory = GlobalAlloc(GHND, bytes);
    auto* payload = static_cast<DROPFILES*>(GlobalLock(memory));
    if (!payload) {
        if (memory) GlobalFree(memory);
        throw std::runtime_error("Could not allocate the test file drop");
    }
    payload->pFiles = sizeof(DROPFILES);
    payload->fWide = TRUE;
    std::memcpy(payload + 1, name.data(), name.size() * sizeof(wchar_t));
    GlobalUnlock(memory);
    // The receiver calls DragFinish and takes ownership of the drop payload.
    SendMessageW(static_cast<HWND>(window), WM_DROPFILES, reinterpret_cast<WPARAM>(memory), 0);
}
