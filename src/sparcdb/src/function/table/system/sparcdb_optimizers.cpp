#include "sparcdb/function/table/system_functions.hpp"

#include "sparcdb/main/config.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/common/enum_util.hpp"
#include "sparcdb/common/enums/optimizer_type.hpp"

namespace sparcdb {

struct SparcDBOptimizersData : public GlobalTableFunctionState {
	SparcDBOptimizersData() : offset(0) {
	}

	vector<string> optimizers;
	idx_t offset;
};

static unique_ptr<FunctionData> SparcDBOptimizersBind(ClientContext &context, TableFunctionBindInput &input,
                                                     vector<LogicalType> &return_types, vector<string> &names) {
	names.emplace_back("name");
	return_types.emplace_back(LogicalType::VARCHAR);

	return nullptr;
}

unique_ptr<GlobalTableFunctionState> SparcDBOptimizersInit(ClientContext &context, TableFunctionInitInput &input) {
	auto result = make_uniq<SparcDBOptimizersData>();
	result->optimizers = ListAllOptimizers();
	return std::move(result);
}

void SparcDBOptimizersFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &data = data_p.global_state->Cast<SparcDBOptimizersData>();
	if (data.offset >= data.optimizers.size()) {
		// finished returning values
		return;
	}
	// start returning values
	// either fill up the chunk or return all the remaining columns
	idx_t count = 0;
	while (data.offset < data.optimizers.size() && count < STANDARD_VECTOR_SIZE) {
		auto &entry = data.optimizers[data.offset++];

		// return values:
		// name, LogicalType::VARCHAR
		output.SetValue(0, count, Value(entry));
		count++;
	}
	output.SetCardinality(count);
}

void SparcDBOptimizersFun::RegisterFunction(BuiltinFunctions &set) {
	set.AddFunction(
	    TableFunction("sparcdb_optimizers", {}, SparcDBOptimizersFunction, SparcDBOptimizersBind, SparcDBOptimizersInit));
}

} // namespace sparcdb
