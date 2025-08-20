#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/common/type_visitor.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/function/function.hpp"
#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/parser/parsed_data/create_aggregate_function_info.hpp"
#include "sparcdb/planner/expression/bound_function_expression.hpp"

namespace sparcdb {

struct CAggregateFunctionInfo : public AggregateFunctionInfo {
	~CAggregateFunctionInfo() override {
		if (extra_info && delete_callback) {
			delete_callback(extra_info);
		}
		extra_info = nullptr;
		delete_callback = nullptr;
	}

	sparcdb_aggregate_state_size state_size = nullptr;
	sparcdb_aggregate_init_t state_init = nullptr;
	sparcdb_aggregate_update_t update = nullptr;
	sparcdb_aggregate_combine_t combine = nullptr;
	sparcdb_aggregate_finalize_t finalize = nullptr;
	sparcdb_aggregate_destroy_t destroy = nullptr;
	sparcdb_function_info extra_info = nullptr;
	sparcdb_delete_callback_t delete_callback = nullptr;
};

struct CAggregateExecuteInfo {
	explicit CAggregateExecuteInfo(CAggregateFunctionInfo &info) : info(info) {
	}

	CAggregateFunctionInfo &info;
	bool success = true;
	string error;
};

struct CAggregateFunctionBindData : public FunctionData {
	explicit CAggregateFunctionBindData(CAggregateFunctionInfo &info) : info(info) {
	}

	unique_ptr<FunctionData> Copy() const override {
		return make_uniq<CAggregateFunctionBindData>(info);
	}
	bool Equals(const FunctionData &other_p) const override {
		auto &other = other_p.Cast<CAggregateFunctionBindData>();
		return info.extra_info == other.info.extra_info && info.update == other.info.update &&
		       info.combine == other.info.combine && info.finalize == other.info.finalize;
	}

	CAggregateFunctionInfo &info;
};

sparcdb::AggregateFunction &GetCAggregateFunction(sparcdb_aggregate_function function) {
	return *reinterpret_cast<sparcdb::AggregateFunction *>(function);
}

sparcdb::AggregateFunctionSet &GetCAggregateFunctionSet(sparcdb_aggregate_function_set function_set) {
	return *reinterpret_cast<sparcdb::AggregateFunctionSet *>(function_set);
}

unique_ptr<FunctionData> CAPIAggregateBind(ClientContext &context, AggregateFunction &function,
                                           vector<unique_ptr<Expression>> &arguments) {
	auto &info = function.function_info->Cast<CAggregateFunctionInfo>();
	return make_uniq<CAggregateFunctionBindData>(info);
}

idx_t CAPIAggregateStateSize(const AggregateFunction &function) {
	auto &function_info = function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();
	CAggregateExecuteInfo exec_info(function_info);
	auto c_function_info = reinterpret_cast<sparcdb_function_info>(&exec_info);
	auto result = function_info.state_size(c_function_info);
	if (!exec_info.success) {
		throw InvalidInputException(exec_info.error);
	}
	return result;
}

void CAPIAggregateStateInit(const AggregateFunction &function, data_ptr_t state) {
	auto &function_info = function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();
	CAggregateExecuteInfo exec_info(function_info);
	auto c_function_info = reinterpret_cast<sparcdb_function_info>(&exec_info);
	function_info.state_init(c_function_info, reinterpret_cast<sparcdb_aggregate_state>(state));
	if (!exec_info.success) {
		throw InvalidInputException(exec_info.error);
	}
}

void CAPIAggregateUpdate(Vector inputs[], AggregateInputData &aggr_input_data, idx_t input_count, Vector &state,
                         idx_t count) {
	DataChunk chunk;
	for (idx_t c = 0; c < input_count; c++) {
		inputs[c].Flatten(count);
		chunk.data.emplace_back(inputs[c]);
	}
	chunk.SetCardinality(count);

	auto &bind_data = aggr_input_data.bind_data->Cast<CAggregateFunctionBindData>();
	auto state_data = FlatVector::GetData<sparcdb_aggregate_state>(state);
	auto c_input_chunk = reinterpret_cast<sparcdb_data_chunk>(&chunk);

	CAggregateExecuteInfo exec_info(bind_data.info);
	auto c_function_info = reinterpret_cast<sparcdb_function_info>(&exec_info);
	bind_data.info.update(c_function_info, c_input_chunk, state_data);
	if (!exec_info.success) {
		throw InvalidInputException(exec_info.error);
	}
}

void CAPIAggregateCombine(Vector &state, Vector &combined, AggregateInputData &aggr_input_data, idx_t count) {
	state.Flatten(count);
	auto &bind_data = aggr_input_data.bind_data->Cast<CAggregateFunctionBindData>();
	auto input_state_data = FlatVector::GetData<sparcdb_aggregate_state>(state);
	auto result_state_data = FlatVector::GetData<sparcdb_aggregate_state>(combined);
	CAggregateExecuteInfo exec_info(bind_data.info);
	auto c_function_info = reinterpret_cast<sparcdb_function_info>(&exec_info);
	bind_data.info.combine(c_function_info, input_state_data, result_state_data, count);
	if (!exec_info.success) {
		throw InvalidInputException(exec_info.error);
	}
}

void CAPIAggregateFinalize(Vector &state, AggregateInputData &aggr_input_data, Vector &result, idx_t count,
                           idx_t offset) {
	state.Flatten(count);
	auto &bind_data = aggr_input_data.bind_data->Cast<CAggregateFunctionBindData>();
	auto input_state_data = FlatVector::GetData<sparcdb_aggregate_state>(state);
	auto result_vector = reinterpret_cast<sparcdb_vector>(&result);

	CAggregateExecuteInfo exec_info(bind_data.info);
	auto c_function_info = reinterpret_cast<sparcdb_function_info>(&exec_info);
	bind_data.info.finalize(c_function_info, input_state_data, result_vector, count, offset);
	if (!exec_info.success) {
		throw InvalidInputException(exec_info.error);
	}
}

void CAPIAggregateDestructor(Vector &state, AggregateInputData &aggr_input_data, idx_t count) {
	auto &bind_data = aggr_input_data.bind_data->Cast<CAggregateFunctionBindData>();
	auto input_state_data = FlatVector::GetData<sparcdb_aggregate_state>(state);
	bind_data.info.destroy(input_state_data, count);
}

} // namespace sparcdb

using sparcdb::GetCAggregateFunction;

sparcdb_aggregate_function sparcdb_create_aggregate_function() {
	auto function = new sparcdb::AggregateFunction("", {}, sparcdb::LogicalType::INVALID, sparcdb::CAPIAggregateStateSize,
	                                              sparcdb::CAPIAggregateStateInit, sparcdb::CAPIAggregateUpdate,
	                                              sparcdb::CAPIAggregateCombine, sparcdb::CAPIAggregateFinalize, nullptr,
	                                              sparcdb::CAPIAggregateBind);
	function->function_info = sparcdb::make_shared_ptr<sparcdb::CAggregateFunctionInfo>();
	return reinterpret_cast<sparcdb_aggregate_function>(function);
}

void sparcdb_destroy_aggregate_function(sparcdb_aggregate_function *function) {
	if (function && *function) {
		auto aggregate_function = reinterpret_cast<sparcdb::AggregateFunction *>(*function);
		delete aggregate_function;
		*function = nullptr;
	}
}

void sparcdb_aggregate_function_set_name(sparcdb_aggregate_function function, const char *name) {
	if (!function || !name) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	aggregate_function.name = name;
}

void sparcdb_aggregate_function_add_parameter(sparcdb_aggregate_function function, sparcdb_logical_type type) {
	if (!function || !type) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	aggregate_function.arguments.push_back(*logical_type);
}

void sparcdb_aggregate_function_set_return_type(sparcdb_aggregate_function function, sparcdb_logical_type type) {
	if (!function || !type) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	aggregate_function.return_type = *logical_type;
}

void sparcdb_aggregate_function_set_functions(sparcdb_aggregate_function function, sparcdb_aggregate_state_size state_size,
                                             sparcdb_aggregate_init_t state_init, sparcdb_aggregate_update_t update,
                                             sparcdb_aggregate_combine_t combine, sparcdb_aggregate_finalize_t finalize) {
	if (!function || !state_size || !state_init || !update || !combine || !finalize) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	auto &function_info = aggregate_function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();
	function_info.state_size = state_size;
	function_info.state_init = state_init;
	function_info.update = update;
	function_info.combine = combine;
	function_info.finalize = finalize;
}

void sparcdb_aggregate_function_set_destructor(sparcdb_aggregate_function function, sparcdb_aggregate_destroy_t destroy) {
	if (!function || !destroy) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	auto &function_info = aggregate_function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();
	function_info.destroy = destroy;
	aggregate_function.destructor = sparcdb::CAPIAggregateDestructor;
}

sparcdb_state sparcdb_register_aggregate_function(sparcdb_connection connection, sparcdb_aggregate_function function) {
	if (!connection || !function) {
		return SparcDBError;
	}

	auto &aggregate_function = GetCAggregateFunction(function);
	sparcdb::AggregateFunctionSet set(aggregate_function.name);
	set.AddFunction(aggregate_function);
	return sparcdb_register_aggregate_function_set(connection, reinterpret_cast<sparcdb_aggregate_function_set>(&set));
}

void sparcdb_aggregate_function_set_special_handling(sparcdb_aggregate_function function) {
	if (!function) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	aggregate_function.null_handling = sparcdb::FunctionNullHandling::SPECIAL_HANDLING;
}

void sparcdb_aggregate_function_set_extra_info(sparcdb_aggregate_function function, void *extra_info,
                                              sparcdb_delete_callback_t destroy) {
	if (!function || !extra_info) {
		return;
	}
	auto &aggregate_function = GetCAggregateFunction(function);
	auto &function_info = aggregate_function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();
	function_info.extra_info = static_cast<sparcdb_function_info>(extra_info);
	function_info.delete_callback = destroy;
}

sparcdb::CAggregateExecuteInfo &GetCAggregateExecuteInfo(sparcdb_function_info info) {
	D_ASSERT(info);
	return *reinterpret_cast<sparcdb::CAggregateExecuteInfo *>(info);
}

void *sparcdb_aggregate_function_get_extra_info(sparcdb_function_info info_p) {
	auto &exec_info = GetCAggregateExecuteInfo(info_p);
	return exec_info.info.extra_info;
}

void sparcdb_aggregate_function_set_error(sparcdb_function_info info_p, const char *error) {
	auto &exec_info = GetCAggregateExecuteInfo(info_p);
	exec_info.error = error;
	exec_info.success = false;
}

sparcdb_aggregate_function_set sparcdb_create_aggregate_function_set(const char *name) {
	if (!name || !*name) {
		return nullptr;
	}
	auto function_set = new sparcdb::AggregateFunctionSet(name);
	return reinterpret_cast<sparcdb_aggregate_function_set>(function_set);
}

void sparcdb_destroy_aggregate_function_set(sparcdb_aggregate_function_set *set) {
	if (set && *set) {
		auto aggregate_function_set = reinterpret_cast<sparcdb::AggregateFunctionSet *>(*set);
		delete aggregate_function_set;
		*set = nullptr;
	}
}

sparcdb_state sparcdb_add_aggregate_function_to_set(sparcdb_aggregate_function_set set,
                                                  sparcdb_aggregate_function function) {
	if (!set || !function) {
		return SparcDBError;
	}
	auto &aggregate_function_set = sparcdb::GetCAggregateFunctionSet(set);
	auto &aggregate_function = GetCAggregateFunction(function);
	aggregate_function_set.AddFunction(aggregate_function);
	return SparcDBSuccess;
}

sparcdb_state sparcdb_register_aggregate_function_set(sparcdb_connection connection,
                                                    sparcdb_aggregate_function_set function_set) {
	if (!connection || !function_set) {
		return SparcDBError;
	}
	auto &set = sparcdb::GetCAggregateFunctionSet(function_set);
	for (idx_t idx = 0; idx < set.Size(); idx++) {
		auto &aggregate_function = set.GetFunctionReferenceByOffset(idx);
		auto &info = aggregate_function.function_info->Cast<sparcdb::CAggregateFunctionInfo>();

		if (aggregate_function.name.empty() || !info.update || !info.combine || !info.finalize) {
			return SparcDBError;
		}
		if (sparcdb::TypeVisitor::Contains(aggregate_function.return_type, sparcdb::LogicalTypeId::INVALID) ||
		    sparcdb::TypeVisitor::Contains(aggregate_function.return_type, sparcdb::LogicalTypeId::ANY)) {
			return SparcDBError;
		}
		for (const auto &argument : aggregate_function.arguments) {
			if (sparcdb::TypeVisitor::Contains(argument, sparcdb::LogicalTypeId::INVALID)) {
				return SparcDBError;
			}
		}
	}

	try {
		auto con = reinterpret_cast<sparcdb::Connection *>(connection);
		con->context->RunFunctionInTransaction([&]() {
			auto &catalog = sparcdb::Catalog::GetSystemCatalog(*con->context);
			sparcdb::CreateAggregateFunctionInfo sf_info(set);
			catalog.CreateFunction(*con->context, sf_info);
		});
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}
