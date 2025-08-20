#define SPARCDB_EXTENSION_MAIN
#include "core_functions_extension.hpp"

#include "core_functions/function_list.hpp"
#include "sparcdb/main/extension_util.hpp"

namespace sparcdb {

void LoadInternal(SparcDB &db) {
	FunctionList::RegisterExtensionFunctions(*db.instance, CoreFunctionList::GetFunctionList());
}

void CoreFunctionsExtension::Load(SparcDB &db) {
	LoadInternal(db);
}

std::string CoreFunctionsExtension::Name() {
	return "core_functions";
}

std::string CoreFunctionsExtension::Version() const {
#ifdef EXT_VERSION_CORE_FUNCTIONS
	return EXT_VERSION_CORE_FUNCTIONS;
#else
	return "";
#endif
}

} // namespace sparcdb

extern "C" {

SPARCDB_EXTENSION_API void core_functions_init(sparcdb::DatabaseInstance &db) {
	sparcdb::SparcDB db_wrapper(db);
	sparcdb::LoadInternal(db_wrapper);
}

SPARCDB_EXTENSION_API const char *core_functions_version() {
	return sparcdb::SparcDB::LibraryVersion();
}
}

#ifndef SPARCDB_EXTENSION_MAIN
#error SPARCDB_EXTENSION_MAIN not defined
#endif
