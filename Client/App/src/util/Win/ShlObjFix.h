#pragma once

// Workaround for VS2015 v140_xp + Windows 7.1A SDK C4091 warning in shlobj.h
// Only disable warning C4091 while including the system header.
#pragma warning(push)
#pragma warning(disable: 4091)
#include <shlobj.h>
#pragma warning(pop)
