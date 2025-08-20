//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/windows_util.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/constants.hpp"
#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/vector.hpp"
#include "sparcdb/common/windows.hpp"

namespace sparcdb {

#ifdef SPARCDB_WINDOWS
class WindowsUtil {
public:
	//! Windows helper functions
	static std::wstring UTF8ToUnicode(const char *input);
	static string UnicodeToUTF8(LPCWSTR input);
	static string UTF8ToMBCS(const char *input, bool use_ansi = false);
};
#endif

} // namespace sparcdb
