#ifndef SPARCDB_PATCH_VERSION
#define SPARCDB_PATCH_VERSION "0"
#endif
#ifndef SPARCDB_MINOR_VERSION
#define SPARCDB_MINOR_VERSION 3
#endif
#ifndef SPARCDB_MAJOR_VERSION
#define SPARCDB_MAJOR_VERSION 1
#endif
#ifndef SPARCDB_VERSION
#define SPARCDB_VERSION "v1.3.0"
#endif
#ifndef SPARCDB_SOURCE_ID
#define SPARCDB_SOURCE_ID "71c5c07cdd"
#endif
#include "sparcdb/function/table/system_functions.hpp"
#include "sparcdb/main/database.hpp"
#include "sparcdb/common/string_util.hpp"
#include "sparcdb/common/platform.hpp"

#include <cstdint>

namespace sparcdb {

struct PragmaVersionData : public GlobalTableFunctionState {
	PragmaVersionData() : finished(false) {
	}

	bool finished;
};

static unique_ptr<FunctionData> PragmaVersionBind(ClientContext &context, TableFunctionBindInput &input,
                                                  vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("library_version");
	return_types.emplace_back(LogicalType::VARCHAR);
	names.emplace_back("source_id");
	return_types.emplace_back(LogicalType::VARCHAR);
	names.emplace_back("codename");
	return_types.emplace_back(LogicalType::VARCHAR);
	return nullptr;
}

static unique_ptr<GlobalTableFunctionState> PragmaVersionInit(ClientContext &context, TableFunctionInitInput &input) {
	return make_uniq<PragmaVersionData>();
}

static void PragmaVersionFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<PragmaVersionData>();
	if (data.finished) {
		// finished returning values
		return;
	}
	output.SetCardinality(1);
	output.SetValue(0, 0, SparcDB::LibraryVersion());
	output.SetValue(1, 0, SparcDB::SourceID());
	output.SetValue(2, 0, SparcDB::ReleaseCodename());

	data.finished = true;
}

void PragmaVersion::RegisterFunction(BuiltinFunctions &set) {
	TableFunction pragma_version("pragma_version", {}, PragmaVersionFunction);
	pragma_version.bind = PragmaVersionBind;
	pragma_version.init_global = PragmaVersionInit;
	set.AddFunction(pragma_version);
}

idx_t SparcDB::StandardVectorSize() {
	return STANDARD_VECTOR_SIZE;
}

const char *SparcDB::SourceID() {
	return SPARCDB_SOURCE_ID;
}

const char *SparcDB::LibraryVersion() {
	return SPARCDB_VERSION;
}

const char *SparcDB::ReleaseCodename() {
	// dev releases have no name
	if (StringUtil::Contains(SPARCDB_VERSION, "-dev")) {
		return "Development Version";
	}
	if (StringUtil::StartsWith(SPARCDB_VERSION, "v1.2.")) {
		return "Histrionicus";
	}
	if (StringUtil::StartsWith(SPARCDB_VERSION, "v1.3.")) {
		return "Ossivalis";
	}
	// add new version names here

	// we should not get here, but let's not fail because of it because tags on forks can be whatever
	return "Unknown Version";
}

string SparcDB::Platform() {
	return SparcDBPlatform();
}

struct PragmaPlatformData : public GlobalTableFunctionState {
	PragmaPlatformData() : finished(false) {
	}

	bool finished;
};

static unique_ptr<FunctionData> PragmaPlatformBind(ClientContext &context, TableFunctionBindInput &input,
                                                   vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("platform");
	return_types.emplace_back(LogicalType::VARCHAR);
	return nullptr;
}

static unique_ptr<GlobalTableFunctionState> PragmaPlatformInit(ClientContext &context, TableFunctionInitInput &input) {
	return make_uniq<PragmaPlatformData>();
}

static void PragmaPlatformFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<PragmaPlatformData>();
	if (data.finished) {
		// finished returning values
		return;
	}
	output.SetCardinality(1);
	output.SetValue(0, 0, SparcDB::Platform());
	data.finished = true;
}

void PragmaPlatform::RegisterFunction(BuiltinFunctions &set) {
	TableFunction pragma_platform("pragma_platform", {}, PragmaPlatformFunction);
	pragma_platform.bind = PragmaPlatformBind;
	pragma_platform.init_global = PragmaPlatformInit;
	set.AddFunction(pragma_platform);
}

} // namespace sparcdb
