/* Copyright 2003-2005 ROBLOX Corporation, All Rights Reserved */

#pragma once

#ifdef _WIN32
// Make sure Winsock2 is used consistently and before windows.h
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _WINSOCKAPI_ // Prevent winsock.h (Winsock 1) from being included before winsock2.h
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#endif

#include <vector>
#include <map>

#include "rbx/Boost.hpp"
#include "rbx/threadsafe.h"
#include "rbx/signal.h"
#include "rbx/TaskScheduler.Job.h"

#include <boost/unordered_map.hpp>
#include <boost/function.hpp>

#include "util/Name.h"
#include "util/Region3.h"
#include "reflection/YieldFunction.h"
#include "v8tree/Instance.h"
#include "v8datamodel/DataModel.h"


