// this file meant to include basic OS .h dependencies.
// obviously, it only supports windows at this time.
#pragma once

#ifdef _WIN32
#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers
#ifndef STRICT
#define STRICT 1
#endif

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif

#   ifndef WIN32_LEAN_AND_MEAN
#       define WIN32_LEAN_AND_MEAN 1
#   endif

#ifndef NOMINMAX
#   define NOMINMAX 1
#endif	

#   ifndef _WINSOCKAPI_
#       include <winsock2.h>
#       define _WINSOCKAPI_
#   endif

#   include <windows.h>
#   include <excpt.h>
#   undef WIN32_LEAN_AND_MEAN
#   undef NOMINMAX

#include <intrin.h>

#endif

#include "RbxBase.h"