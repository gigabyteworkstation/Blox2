/* Copyright 2003-2008 ROBLOX Corporation, All Rights Reserved */

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#endif

#include "BoostAppend.h"

#include "v8datamodel/PartInstance.h"
#include <boost/multi_index/hashed_index.hpp>

std::size_t boost::hash_value(const shared_ptr<RBX::PartInstance>& b)
{
	boost::hash<void*> hasher;
	return hasher(b.get());
}
