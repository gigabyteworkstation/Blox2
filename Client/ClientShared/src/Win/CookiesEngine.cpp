#include "CookiesEngine.h"
#include "format_string.h"

#ifdef _WIN32 
#include <Windows.h>
#include <winreg.h>
#endif

#include <boost/interprocess/sync/named_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>

const TCHAR rbxRegPath[] = _T("Software\\ROBLOX Corporation\\Roblox");
const TCHAR rbxRegName[] = _T("CPath");
const char CookieFileMutexName[] = "RobloxCookieEngineMutex";

namespace
{
	bool IsFileExists(const wchar_t* name)
	{
#ifdef UNICODE
		std::wstring fileName = name;
#else
		std::string fileName = convert_w2s(std::wstring(name));
#endif
		HANDLE file = CreateFile(fileName.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		bool exists = false;
		if (file != INVALID_HANDLE_VALUE)
		{
			exists = true;
			CloseHandle(file);
		}
        
		return exists;
	}
}

bool CookiesEngine::reportValue(CookiesEngine &engine, std::string key, std::string value)
{
	int rCounter = 10;
	
	while (rCounter >= 0)
	{
		int result = engine.SetValue(key, value);
		if (result == 0)
		{
			break;
		}
		::Sleep(50);
		rCounter --;
	}
	
	return rCounter >= 0 ? true : false;
}


std::wstring CookiesEngine::getCookiesFilePath()
{
    HKEY hKey = nullptr;
    TCHAR path[MAX_PATH] = { 0 };
    DWORD size = sizeof(path);

    if (RegOpenKeyEx(
        HKEY_CURRENT_USER,
        rbxRegPath,
        0,
        KEY_READ,
        &hKey
    ) == ERROR_SUCCESS)
    {
        RegQueryValueEx(
            hKey,
            rbxRegName,
            nullptr,
            nullptr,
            reinterpret_cast<LPBYTE>(path),
            &size
        );
        RegCloseHandle(hKey);
    }

#ifdef UNICODE
    return path;
#else
    return convert_s2w(path);
#endif
}


void CookiesEngine::setCookiesFilePath(std::wstring &path)
{
    HKEY hKey = nullptr;
    DWORD disposition;

    if (RegCreateKeyEx(
        HKEY_CURRENT_USER,
        rbxRegPath,
        0,
        nullptr,
        0,
        KEY_WRITE,
        nullptr,
        &hKey,
        &disposition
    ) == ERROR_SUCCESS)
    {
#ifdef UNICODE
        RegSetValueEx(
            hKey,
            rbxRegName,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(path.c_str()),
            static_cast<DWORD>((path.size() + 1) * sizeof(wchar_t))
        );
#else
        std::string s = convert_w2s(path);
        RegSetValueEx(
            hKey,
            rbxRegName,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(s.c_str()),
            static_cast<DWORD>(s.size() + 1)
        );
#endif
        RegCloseHandle(hKey);
    }
}

#pragma warning(disable:4996)

static char chars[] = {'&', '='};

CookiesEngine::CookiesEngine(std::wstring path)
{
	fileName = path;
	FILE *f = fopen(convert_w2s(path).c_str(), "a");
	if (f)
	{
		fclose(f);
	}
}

void CookiesEngine::ParseFileContent(std::fstream &f)
{
	f.seekg(0, std::ios::end);
	int len = (int)f.tellg();
	std::vector<char> buf(len + 1);
	f.seekg(0, std::ios::beg);
	f.read(&buf[0], len);
	buf[len] = 0;
	
	std::string data(&buf[0]);
    
	int s = 0;
	while(true)
	{
		int e = data.find(chars[0], s);
		if (e == -1)
		{
			break;
		}
        
		std::string pair = data.substr(s, e - s);
		if (!pair.empty())
		{
			int m = pair.find(chars[1]);
            
			std::string key = pair.substr(0, m);
			std::string value = pair.substr(m + 1, pair.length());
            
			values.insert(std::pair<std::string, std::string>(key, value));
		}
		s = e + 1;
	}
}

void CookiesEngine::FlushContent(std::fstream &f)
{
	std::map<std::string, std::string>::iterator i;
    
	f.seekg(0, std::ios::end);
	int len = (int)f.tellg();
	f.seekg(0, std::ios::beg);
	for (int k = 0; k < len;k ++)
	{
		f << " ";
	}
	f.flush();
    
	f.seekg(0, std::ios::beg);
	for (i = values.begin(); i != values.end(); i++)
	{
		f << (*i).first << chars[1] << (*i).second << chars[0];
	}
	f.flush();
}

int CookiesEngine::SetValue(std::string key, std::string value)
{
    
	if (fileName.empty())
	{
		return -1;
	}

	if (!IsFileExists(fileName.c_str()))
	{
		return -1;
	}
    
	try
	{
		boost::interprocess::named_mutex mutex(boost::interprocess::open_or_create, CookieFileMutexName);
		boost::interprocess::scoped_lock<boost::interprocess::named_mutex> lock(mutex);
		
		std::fstream f(fileName.c_str());

		if (!f.is_open())
		{
			return -1;
		}
		
		values.clear();
		ParseFileContent(f);
		
		values[key] = value;
		FlushContent(f);
		
		f.close();
		
		return 0;
	}
	catch (boost::interprocess::interprocess_exception &ex)
	{
		return -1;
	}
}

std::string CookiesEngine::GetValue(std::string key, int *errorCode, bool *exists)
{
	if (fileName.empty())
	{
		*errorCode = -1;
		return std::string("");
	}
    
	*exists = false;
	*errorCode = 0;
    
	if (!IsFileExists(fileName.c_str()))
	{
		*errorCode = -1;
		return std::string("");
	}
    
	std::string valueResult;
	
	try
	{
		boost::interprocess::named_mutex mutex(boost::interprocess::open_or_create, CookieFileMutexName);
		
		boost::posix_time::ptime timeout = boost::posix_time::microsec_clock::universal_time() + 
		                                     boost::posix_time::milliseconds(1);
		
		if (!mutex.timed_lock(timeout))
		{
			return std::string("");
		}
		
		struct MutexUnlocker {
			boost::interprocess::named_mutex& m;
			MutexUnlocker(boost::interprocess::named_mutex& mutex) : m(mutex) {}
			~MutexUnlocker() { m.unlock(); }
		} unlocker(mutex);
		
		std::fstream f(fileName.c_str());

		if (!f.is_open())
		{
			*errorCode = -1;
		}
		else
		{
			values.clear();
			ParseFileContent(f);
			
			std::map<std::string, std::string>::iterator i;
			for (i = values.begin(); i != values.end(); i++)
			{
				if ((*i).first == key)
				{
					*exists = true;
					valueResult = (*i).second;
					break;
				}
			}
			
			f.close();
		}
	}
	catch (boost::interprocess::interprocess_exception &ex)
	{
		*errorCode = -1;
	}

	return valueResult;
}

int CookiesEngine::DeleteValue(std::string key)
{
    
	if (fileName.empty())
	{
		return -1;
	}
    
	if (!IsFileExists(fileName.c_str()))
	{
		return -1;
	}
    
	try
	{
		boost::interprocess::named_mutex mutex(boost::interprocess::open_or_create, CookieFileMutexName);
		boost::interprocess::scoped_lock<boost::interprocess::named_mutex> lock(mutex);
		
		std::fstream f(fileName.c_str());

		if (!f.is_open())
		{
			return -1;
		}
		
		values.clear();
		ParseFileContent(f);
		
		std::map<std::string, std::string>::iterator i;
		for (i = values.begin(); i != values.end(); i++)
		{
			if ((*i).first == key)
			{
				values.erase(i);
				FlushContent(f);
				break;
			}
		}
		
		f.close();
		return 0;
	}
	catch (boost::interprocess::interprocess_exception &ex)
	{
		return -1;
	}
}

#pragma warning(default:4996)