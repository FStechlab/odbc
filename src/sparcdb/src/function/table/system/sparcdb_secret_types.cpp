#include "sparcdb/function/table/system_functions.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/common/enum_util.hpp"
#include "sparcdb/main/secret/secret_manager.hpp"
#include "sparcdb/main/secret/secret.hpp"

namespace sparcdb {

struct SparcDBSecretTypesData : public GlobalTableFunctionState {
	SparcDBSecretTypesData() : offset(0) {
	}

	vector<SecretType> types;
	idx_t offset;
};

static unique_ptr<FunctionData> SparcDBSecretTypesBind(ClientContext &context, TableFunctionBindInput &input,
                                                      vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("type");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("default_provider");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("extension");
	return_types.emplace_back(LogicalType::VARCHAR);

	return nullptr;
}

unique_ptr<GlobalTableFunctionState> SparcDBSecretTypesInit(ClientContext &context, TableFunctionInitInput &input) {
	auto result = make_uniq<SparcDBSecretTypesData>();

	auto &secret_manager = SecretManager::Get(context);
	result->types = secret_manager.AllSecretTypes();

	return std::move(result);
}

void SparcDBSecretTypesFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<SparcDBSecretTypesData>();
	if (data.offset >= data.types.size()) {
		// finished returning values
		return;
	}
	// start returning values
	// either fill up the chunk or return all the remaining columns
	idx_t count = 0;
	while (data.offset < data.types.size() && count < STANDARD_VECTOR_SIZE) {
		auto &entry = data.types[data.offset++];

		// return values:
		// type, LogicalType::VARCHAR
		output.SetValue(0, count, Value(entry.name));
		// default_provider, LogicalType::VARCHAR
		output.SetValue(1, count, Value(entry.default_provider));
		// extension, LogicalType::VARCHAR
		output.SetValue(2, count, Value(entry.extension));

		count++;
	}
	output.SetCardinality(count);
}

void SparcDBSecretTypesFun::RegisterFunction(BuiltinFunctions &set) {
	set.AddFunction(TableFunction("sparcdb_secret_types", {}, SparcDBSecretTypesFunction, SparcDBSecretTypesBind,
	                              SparcDBSecretTypesInit));
}

} // namespace sparcdb
