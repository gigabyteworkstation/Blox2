#include <string>
#include <locale>
#include <codecvt>

namespace RBX {

	// Convert wstring to UTF-8 string
	 std::string utf8_encode(const std::wstring& wstr)
	{
		std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
		return conv.to_bytes(wstr);
	}

	// Convert UTF-8 string to wstring
	 std::wstring utf8_decode(const std::string& str)
	{
		std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
		return conv.from_bytes(str);
	}

}
