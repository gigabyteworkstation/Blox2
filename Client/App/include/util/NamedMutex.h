#pragma once

#ifdef _WIN32
// Ensure Winsock2 is used and winsock.h is not pulled in before it
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _WINSOCKAPI_ // Prevent winsock.h (Winsock 1) from being included before winsock2.h
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

namespace RBX
{
class ScopedNamedMutex
{
    HANDLE hMutex;

public:
    ScopedNamedMutex(const char* name);
    ~ScopedNamedMutex();
};
} // namespace RBX
#endif // #ifdef _WIN32