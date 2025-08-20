#include "sparcdb/function/table/system_functions.hpp"

#include "sparcdb/common/file_system.hpp"
#include "sparcdb/common/map.hpp"
#include "sparcdb/common/string_util.hpp"
#include "sparcdb/common/multi_file/multi_file_reader.hpp"
#include "sparcdb/function/function_set.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/main/database.hpp"
#include "sparcdb/main/extension_helper.hpp"
#include "sparcdb/main/secret/secret_manager.hpp"

namespace sparcdb {

struct SparcDBWhichSecretData : public GlobalTableFunctionState {
	SparcDBWhichSecretData() : finished(false) {
	}
	bool finished;
};

struct SparcDBWhichSecretBindData : public TableFunctionData {
	explicit SparcDBWhichSecretBindData(TableFunctionBindInput &tf_input) : inputs(tf_input.inputs) {};

	sparcdb::vector<sparcdb::Value> inputs;
};

static unique_ptr<FunctionData> SparcDBWhichSecretBind(ClientContext &context, TableFunctionBindInput &input,
                                                      vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("name");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("persistent");
	return_types.emplace_back(LogicalType::VARCHAR);

	names.emplace_back("storage");
	return_types.emplace_back(LogicalType::VARCHAR);

	return make_uniq<SparcDBWhichSecretBindData>(input);
}

unique_ptr<GlobalTableFunctionState> SparcDBWhichSecretInit(ClientContext &context, TableFunctionInitInput &input) {
	return make_uniq<SparcDBWhichSecretData>();
}

void SparcDBWhichSecretFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<SparcDBWhichSecretData>();
	if (data.finished) {
		// finished returning values
		return;
	}
	auto &bind_data = data_p.bind_data->Cast<SparcDBWhichSecretBindData>();

	auto &secret_manager = SecretManager::Get(context);
	auto transaction = CatalogTransaction::GetSystemCatalogTransaction(context);

	auto &inputs = bind_data.inputs;
	auto path = inputs[0].ToString();
	auto type = inputs[1].ToString();
	auto secret_match = secret_manager.LookupSecret(transaction, path, type);
	if (secret_match.HasMatch()) {
		auto &secret_entry = *secret_match.secret_entry;
		output.SetCardinality(1);
		output.SetValue(0, 0, secret_entry.secret->GetName());
		output.SetValue(1, 0, EnumUtil::ToString(secret_entry.persist_type));
		output.SetValue(2, 0, secret_entry.storage_mode);
	}
	data.finished = true;
}

void SparcDBWhichSecretFun::RegisterFunction(BuiltinFunctions &set) {
	set.AddFunction(TableFunction("which_secret", {sparcdb::LogicalType::VARCHAR, sparcdb::LogicalType::VARCHAR},
	                              SparcDBWhichSecretFunction, SparcDBWhichSecretBind, SparcDBWhichSecretInit));
}

} // namespace sparcdb
