#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <cstring>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")

// The caller owns the double-NUL-terminated UTF-16 list until return.
static HGLOBAL make_drop(const wchar_t* names, size_t bytes) {
    HGLOBAL mem = GlobalAlloc(GHND, sizeof(DROPFILES) + bytes);
    if (!mem) return nullptr;
    auto drop = static_cast<DROPFILES*>(GlobalLock(mem));
    if (!drop) {
        GlobalFree(mem);
        return nullptr;
    }
    drop->pFiles = sizeof(DROPFILES);
    drop->fWide = TRUE;
    memcpy(drop + 1, names, bytes);
    GlobalUnlock(mem);
    return mem;
}

static bool drag_files(HWND owner, HGLOBAL mem) {
    IDataObject* data = nullptr;
    HRESULT hr = SHCreateDataObject(nullptr, 0, nullptr, nullptr, IID_PPV_ARGS(&data));
    if (SUCCEEDED(hr)) {
        FORMATETC format = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        STGMEDIUM medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = mem;
        hr = data->SetData(&format, &medium, TRUE);
        if (SUCCEEDED(hr)) {
            mem = nullptr; // owned by the data object
            DWORD effect = DROPEFFECT_NONE;
            if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
                hr = SHDoDragDrop(owner, data, nullptr, DROPEFFECT_COPY, &effect);
        }
        data->Release();
    }
    if (mem) GlobalFree(mem);
    return SUCCEEDED(hr);
}

extern "C" int planner_transfer(HWND owner, const wchar_t* names, size_t bytes, int drag) {
    HGLOBAL mem = make_drop(names, bytes);
    if (!mem) return 0;
    if (drag) {
        if (FAILED(OleInitialize(nullptr))) {
            GlobalFree(mem);
            return 0;
        }
        bool ok = drag_files(owner, mem);
        OleUninitialize();
        return ok;
    }
    if (OpenClipboard(owner)) {
        if (EmptyClipboard() && SetClipboardData(CF_HDROP, mem))
            mem = nullptr; // owned by Windows
        CloseClipboard();
    }
    if (mem) GlobalFree(mem);
    return !mem;
}
