#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace {
    struct Color { float rgb[3]; unsigned packed; bool set; };
    constexpr unsigned maxVisualType = 13 * 512;
    Color colors[maxVisualType]{};
    DWORD lastRead = 0;

    void ApplyColor(unsigned visual, unsigned r, unsigned g, unsigned b)
    {
        if (!visual || visual >= maxVisualType || r > 255 || g > 255 || b > 255) return;
        auto& color = colors[visual];
        const unsigned packed = (r << 16) | (g << 8) | b;
        if (color.set && color.packed == packed) return;
        color = {{r / 255.f, g / 255.f, b / 255.f}, packed, true};

    }

    bool ReadText(const wchar_t* path, char* text, DWORD capacity)
    {
        HANDLE file = CreateFileW(path, GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        DWORD read = 0;
        const BOOL ok = ReadFile(file, text, capacity - 1, &read, nullptr);
        CloseHandle(file);
        text[read] = 0;
        return ok && read;
    }

    void ReadPalette(const wchar_t* path, FILETIME& lastVersion)
    {
        WIN32_FILE_ATTRIBUTE_DATA attr{};
        if (!GetFileAttributesExW(path,GetFileExInfoStandard,&attr) ||
                CompareFileTime(&attr.ftLastWriteTime,&lastVersion)==0) return;
        char palette[8192]{};
        if (!ReadText(path,palette,sizeof(palette))) return;
        lastVersion=attr.ftLastWriteTime;
        char* remainder=nullptr;
        for(char* row=strtok_s(palette,"\n",&remainder);row;row=strtok_s(nullptr,"\n",&remainder)) {
            unsigned visual,r,g,b;
            if (sscanf_s(row,"%u %u %u %u",&visual,&r,&g,&b)==4) ApplyColor(visual,r,g,b);
        }
    }

    void RefreshColors()
    {
        const DWORD now = GetTickCount();
        if (now-lastRead < 80) return;
        lastRead=now;
        static FILETIME selectionVersion{}, gameVersion{};
        ReadPalette(L"Data\\Interface\\GFx\\GlowRGB\\selection-palette.txt",selectionVersion);
        ReadPalette(L"Data\\Interface\\GFx\\GlowRGB\\palette.txt",gameVersion);
        char reply[192]{};
        if (!ReadText(L"Data\\Interface\\GFx\\GlowRGB\\reply.txt", reply, sizeof(reply))) return;
        unsigned token,op,ok,r,g,b,model,serial,visual,has;
        if (sscanf_s(reply,"token=%u&op=%u&ok=%u&r=%u&g=%u&b=%u&model=%u&serial=%u&type=%u&has=%u",
                &token,&op,&ok,&r,&g,&b,&model,&serial,&visual,&has)==10 &&
            token && ok==1 && op>=1 && op<=4 && has==1 && visual%512==model)
            ApplyColor(visual,r,g,b);
    }

}

extern "C" const float* __stdcall ReadGlow(unsigned type)
{

    if (type >= maxVisualType) return nullptr;
    RefreshColors();
    const auto& color = colors[type];
    return color.set ? color.rgb : nullptr;
}
#pragma comment(linker, "/EXPORT:ReadGlow=_ReadGlow@4")
