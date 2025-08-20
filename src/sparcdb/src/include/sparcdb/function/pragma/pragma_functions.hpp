//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/pragma/pragma_functions.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/pragma_function.hpp"
#include "sparcdb/function/built_in_functions.hpp"

namespace sparcdb {

struct PragmaQueries {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaFunctions {
	static void RegisterFunction(BuiltinFunctions &set);
};

string PragmaShowTables();
string PragmaShowTablesExpanded();
string PragmaShowDatabases();
string PragmaShowVariables();
string PragmaShow(const string &table_name);

} // namespace sparcdb
