#include <cassert>
#include <string>
#include <vector>
#include "transfer.cpp"
#include <shellapi.h>

static void verify(HGLOBAL mem, const std::vector<std::wstring>& expected) {
    HDROP drop = reinterpret_cast<HDROP>(mem);
    assert(DragQueryFileW(drop, 0xffffffff, nullptr, 0) == expected.size());
    for (UINT i = 0; i < expected.size(); ++i) {
        wchar_t buf[512] = {};
        assert(DragQueryFileW(drop, i, buf, 512));
        assert(expected[i] == buf);
    }
}

int main() {
    assert(SUCCEEDED(OleInitialize(nullptr)));
    auto owner = CreateWindowW(L"STATIC", L"test", 0, 0, 0, 1, 1, HWND_MESSAGE, nullptr, nullptr, nullptr);
    assert(owner);
    std::vector<std::wstring> paths;
    std::wstring names;
    for (auto path : {L"C:\\test\\中文 & #.png", L"\\\\example.invalid\\share\\a b.xlsx"}) {
        paths.push_back(path);
        names.append(path).push_back(0);
        auto bytes = (names.size() + 1) * sizeof(wchar_t);
        assert(planner_transfer(owner, names.c_str(), bytes, 0));
        assert(OpenClipboard(owner));
        verify(GetClipboardData(CF_HDROP), paths);
        EmptyClipboard();
        CloseClipboard();
        IDataObject* data = nullptr;
        assert(SUCCEEDED(SHCreateDataObject(nullptr, 0, nullptr, nullptr, IID_PPV_ARGS(&data))));
        FORMATETC format = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        STGMEDIUM medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = make_drop(names.c_str(), bytes);
        assert(SUCCEEDED(data->SetData(&format, &medium, TRUE)));
        STGMEDIUM result = {};
        assert(SUCCEEDED(data->GetData(&format, &result)));
        verify(result.hGlobal, paths);
        ReleaseStgMedium(&result);
        data->Release();
    }
    DestroyWindow(owner);
    OleUninitialize();
}

