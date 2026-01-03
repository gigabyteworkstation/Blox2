#include "StringConv.h"

#if !defined(__linux) && !defined(__APPLE__)
#include <windows.h>
#endif

namespace RBX {
#if !defined(__linux) && !defined(__APPLE__)
std::string utf8_encode(const std::wstring& path)
{
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &path[0], (int)path.size(), NULL, 0, NULL, NULL);
    std::string tgt(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &path[0], (int)path.size(), &tgt[0], size_needed, NULL, NULL);
    return tgt;
}

std::wstring utf8_decode(const std::string& path)
{
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &path[0], (int)path.size(), NULL, 0);
    std::wstring tgt(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &path[0], (int)path.size(), &tgt[0], size_needed);
    return tgt;
}
#else
std::string utf8_encode(const std::string& path)
{
    return path;
}
std::string utf8_decode(const std::string& path)
{
    return path;
}
#endif

}
