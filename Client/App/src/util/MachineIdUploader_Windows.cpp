#include "RbxPlatform.h"
#include "stdafx.h"

#include "util/MachineIdUploader.h"

#include "rbx/Debug.h"

#include <Iphlpapi.h>

#pragma comment(lib, "Iphlpapi.lib")

using namespace RBX;

bool MachineIdUploader::fillMachineId(MachineId* out) {

	// Query how much space is required for adapter info
	ULONG addressBufferSize = 0;
	DWORD result = GetAdaptersInfo(NULL, &addressBufferSize);
	if (result != ERROR_BUFFER_OVERFLOW || addressBufferSize == 0)
	{
		return false;
	}

	// Allocate buffer for adapter info
	PIP_ADAPTER_INFO addressBuffer = static_cast<PIP_ADAPTER_INFO>(
		HeapAlloc(GetProcessHeap(), 0, addressBufferSize));
	if (!addressBuffer)
	{
		return false;
	}

	bool success = false;
	result = GetAdaptersInfo(addressBuffer, &addressBufferSize);
	if (result == ERROR_SUCCESS)
	{
		for (PIP_ADAPTER_INFO currentAdapter = addressBuffer;
			currentAdapter != NULL;
			currentAdapter = currentAdapter->Next)
		{
			// Only consider physical Ethernet adapters
			if (currentAdapter->Type == MIB_IF_TYPE_ETHERNET)
			{
				// Clamp to the size of our MacAddress structure
				const size_t maxBytes = MacAddress::kBytesInMacAddress;
				const size_t bytesAvailable = currentAdapter->AddressLength;
				const size_t bytesToCopy = (bytesAvailable < maxBytes) ? bytesAvailable : maxBytes;

				out->macAddresses.resize(out->macAddresses.size() + 1);
				for (size_t i = 0; i < bytesToCopy; ++i)
				{
					out->macAddresses.back().address[i] = currentAdapter->Address[i];
				}
			}
		}

		success = !out->macAddresses.empty();
	}

	HeapFree(GetProcessHeap(), 0, addressBuffer);

	return success;
}
