#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <cstring>
#include <string>
#include "core/Error.h"

void dropTestImage(void* window, const std::string& path)
{
    int wideLen=MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if(wideLen<=0)
    {
        throw AppError("Could not convert test image path");
    }
    wchar_t* wideBuf=new wchar_t[wideLen];
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wideBuf, wideLen);
    std::size_t bytes=sizeof(DROPFILES)+static_cast<std::size_t>(wideLen+1)*sizeof(wchar_t);
    HGLOBAL memory=GlobalAlloc(GHND, bytes);
    DROPFILES* payload=static_cast<DROPFILES*>(GlobalLock(memory));
    if(payload==nullptr)
    {
        delete[] wideBuf;
        if(memory!=nullptr)
        {
            GlobalFree(memory);
        }
        throw AppError("Could not allocate the test file drop");
    }
    payload->pFiles=sizeof(DROPFILES);
    payload->fWide=TRUE;
    std::memcpy(payload+1, wideBuf, static_cast<std::size_t>(wideLen)*sizeof(wchar_t));
    delete[] wideBuf;
    GlobalUnlock(memory);
    SendMessageW(static_cast<HWND>(window), WM_DROPFILES, reinterpret_cast<WPARAM>(memory), 0);
}
