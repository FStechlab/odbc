#include "sparcdb/function/table/system_functions.hpp"

#include "sparcdb/main/client_context.hpp"
#include "sparcdb/parser/parser.hpp"
#include "sparcdb/parser/parser_options.hpp"
#include "sparcdb/logging/log_manager.hpp"
#include "sparcdb/logging/log_storage.hpp"
#include "sparcdb/parser/tableref/subqueryref.hpp"

namespace sparcdb {

struct SparcDBLogData : public GlobalTableFunctionState {
	explicit SparcDBLogData(shared_ptr<LogStorage> log_storage_p) : log_storage(std::move(log_storage_p)) {
		scan_state = log_storage->CreateScanEntriesState();
		log_storage->InitializeScanEntries(*scan_state);
	}
	SparcDBLogData() : log_storage(nullptr) {
	}

	//! The log storage we are scanning
	shared_ptr<LogStorage> log_storage;
	unique_ptr<LogStorageScanState> scan_state;
};

static unique_ptr<FunctionData> SparcDBLogBind(ClientContext &context, TableFunctionBindInput &input,
                                              vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("context_id");
	return_types.emplace_back(LogicalType::UBIGINT);

	names.emplace_back("timestamp");
	return_types.emplace_back(LogicalType::TIMESTAMP);

	names.emplace_back("type");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("log_level");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("message");
	return_types.emplace_back(LogicalType::VARCHAR);

	return nullptr;
}

unique_ptr<GlobalTableFunctionState> SparcDBLogInit(ClientContext &context, TableFunctionInitInput &input) {
	if (LogManager::Get(context).CanScan()) {
		return make_uniq<SparcDBLogData>(LogManager::Get(context).GetLogStorage());
	}
	return make_uniq<SparcDBLogData>();
}

void SparcDBLogFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<SparcDBLogData>();
	if (data.log_storage) {
		data.log_storage->ScanEntries(*data.scan_state, output);
	}
}

void SparcDBLogFun::RegisterFunction(BuiltinFunctions &set) {
	TableFunction logs_fun("sparcdb_logs", {}, SparcDBLogFunction, SparcDBLogBind, SparcDBLogInit);
	set.AddFunction(logs_fun);
}

} // namespace sparcdb
