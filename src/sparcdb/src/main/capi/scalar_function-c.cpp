#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/common/type_visitor.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/function/function.hpp"
#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/parser/parsed_data/create_scalar_function_info.hpp"
#include "sparcdb/planner/expression/bound_function_expression.hpp"

namespace sparcdb {

struct CScalarFunctionInfo : public ScalarFunctionInfo {
	~CScalarFunctionInfo() override {
		if (extra_info && delete_callback) {
			delete_callback(extra_info);
		}
		extra_info = nullptr;
		delete_callback = nullptr;
	}

	sparcdb_scalar_function_bind_t bind = nullptr;
	sparcdb_scalar_function_t function = nullptr;
	sparcdb_function_info extra_info = nullptr;
	sparcdb_delete_callback_t delete_callback = nullptr;
};

struct CScalarFunctionBindData : public FunctionData {
	explicit CScalarFunctionBindData(CScalarFunctionInfo &info) : info(info) {
	}
	~CScalarFunctionBindData() override {
		if (bind_data && delete_callback) {
			delete_callback(bind_data);
		}
		bind_data = nullptr;
		delete_callback = nullptr;
	}

	unique_ptr<FunctionData> Copy() const override {
		return make_uniq<CScalarFunctionBindData>(info);
	}
	bool Equals(const FunctionData &other_p) const override {
		auto &other = other_p.Cast<CScalarFunctionBindData>();
		return info.extra_info == other.info.extra_info && info.function == other.info.function;
	}

	CScalarFunctionInfo &info;
	void *bind_data = nullptr;
	sparcdb_delete_callback_t delete_callback = nullptr;
};

struct CScalarFunctionInternalBindInfo {
	CScalarFunctionInternalBindInfo(ClientContext &context, ScalarFunction &bound_function,
	                                vector<unique_ptr<Expression>> &arguments, CScalarFunctionBindData &bind_data)
	    : context(context), bound_function(bound_function), arguments(arguments), bind_data(bind_data) {
	}

	ClientContext &context;
	ScalarFunction &bound_function;
	vector<unique_ptr<Expression>> &arguments;
	CScalarFunctionBindData &bind_data;

	bool success = true;
	string error = "";
};

struct CScalarFunctionInternalFunctionInfo {
	explicit CScalarFunctionInternalFunctionInfo(const CScalarFunctionBindData &bind_data)
	    : bind_data(bind_data), success(true) {};

	const CScalarFunctionBindData &bind_data;

	bool success;
	string error = "";
};

//===--------------------------------------------------------------------===//
// Helper Functions
//===--------------------------------------------------------------------===//

sparcdb::ScalarFunction &GetCScalarFunction(sparcdb_scalar_function function) {
	return *reinterpret_cast<sparcdb::ScalarFunction *>(function);
}

sparcdb::ScalarFunctionSet &GetCScalarFunctionSet(sparcdb_scalar_function_set set) {
	return *reinterpret_cast<sparcdb::ScalarFunctionSet *>(set);
}

sparcdb::CScalarFunctionInternalBindInfo &GetCScalarFunctionBindInfo(sparcdb_bind_info info) {
	D_ASSERT(info);
	return *reinterpret_cast<sparcdb::CScalarFunctionInternalBindInfo *>(info);
}

sparcdb_bind_info ToCScalarFunctionBindInfo(sparcdb::CScalarFunctionInternalBindInfo &info) {
	return reinterpret_cast<sparcdb_bind_info>(&info);
}

sparcdb::CScalarFunctionInternalFunctionInfo &GetCScalarFunctionInfo(sparcdb_function_info info) {
	D_ASSERT(info);
	return *reinterpret_cast<sparcdb::CScalarFunctionInternalFunctionInfo *>(info);
}

sparcdb_function_info ToCScalarFunctionInfo(sparcdb::CScalarFunctionInternalFunctionInfo &info) {
	return reinterpret_cast<sparcdb_function_info>(&info);
}

//===--------------------------------------------------------------------===//
// Scalar Function Callbacks
//===--------------------------------------------------------------------===//

unique_ptr<FunctionData> CScalarFunctionBind(ClientContext &context, ScalarFunction &bound_function,
                                             vector<unique_ptr<Expression>> &arguments) {
	auto &info = bound_function.function_info->Cast<CScalarFunctionInfo>();
	D_ASSERT(info.function);

	auto result = make_uniq<CScalarFunctionBindData>(info);
	if (info.bind) {
		CScalarFunctionInternalBindInfo bind_info(context, bound_function, arguments, *result);
		info.bind(ToCScalarFunctionBindInfo(bind_info));
		if (!bind_info.success) {
			throw BinderException(bind_info.error);
		}
	}

	return std::move(result);
}

void CAPIScalarFunction(DataChunk &input, ExpressionState &state, Vector &result) {
	auto &function = state.expr.Cast<BoundFunctionExpression>();
	auto &bind_info = function.bind_info;
	auto &c_bind_info = bind_info->Cast<CScalarFunctionBindData>();

	auto all_const = input.AllConstant();
	input.Flatten();
	auto c_input = reinterpret_cast<sparcdb_data_chunk>(&input);
	auto c_result = reinterpret_cast<sparcdb_vector>(&result);

	CScalarFunctionInternalFunctionInfo function_info(c_bind_info);
	auto c_function_info = ToCScalarFunctionInfo(function_info);
	c_bind_info.info.function(c_function_info, c_input, c_result);
	if (!function_info.success) {
		throw InvalidInputException(function_info.error);
	}
	if (all_const && (input.size() == 1 || function.function.stability != FunctionStability::VOLATILE)) {
		result.SetVectorType(VectorType::CONSTANT_VECTOR);
	}
}

} // namespace sparcdb

using sparcdb::GetCScalarFunction;
using sparcdb::GetCScalarFunctionBindInfo;
using sparcdb::GetCScalarFunctionInfo;
using sparcdb::GetCScalarFunctionSet;

sparcdb_scalar_function sparcdb_create_scalar_function() {
	auto function = new sparcdb::ScalarFunction("", {}, sparcdb::LogicalType::INVALID, sparcdb::CAPIScalarFunction,
	                                           sparcdb::CScalarFunctionBind);
	function->function_info = sparcdb::make_shared_ptr<sparcdb::CScalarFunctionInfo>();
	return reinterpret_cast<sparcdb_scalar_function>(function);
}

void sparcdb_destroy_scalar_function(sparcdb_scalar_function *function) {
	if (function && *function) {
		auto scalar_function = reinterpret_cast<sparcdb::ScalarFunction *>(*function);
		delete scalar_function;
		*function = nullptr;
	}
}

void sparcdb_scalar_function_set_name(sparcdb_scalar_function function, const char *name) {
	if (!function || !name) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	scalar_function.name = name;
}

void sparcdb_scalar_function_set_varargs(sparcdb_scalar_function function, sparcdb_logical_type type) {
	if (!function || !type) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	scalar_function.varargs = *logical_type;
}

void sparcdb_scalar_function_set_special_handling(sparcdb_scalar_function function) {
	if (!function) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	scalar_function.null_handling = sparcdb::FunctionNullHandling::SPECIAL_HANDLING;
}

void sparcdb_scalar_function_set_volatile(sparcdb_scalar_function function) {
	if (!function) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	scalar_function.stability = sparcdb::FunctionStability::VOLATILE;
}

void sparcdb_scalar_function_add_parameter(sparcdb_scalar_function function, sparcdb_logical_type type) {
	if (!function || !type) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	scalar_function.arguments.push_back(*logical_type);
}

void sparcdb_scalar_function_set_return_type(sparcdb_scalar_function function, sparcdb_logical_type type) {
	if (!function || !type) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	scalar_function.return_type = *logical_type;
}

void *sparcdb_scalar_function_get_extra_info(sparcdb_function_info info) {
	if (!info) {
		return nullptr;
	}
	auto &function_info = GetCScalarFunctionInfo(info);
	return function_info.bind_data.info.extra_info;
}

void *sparcdb_scalar_function_get_bind_data(sparcdb_function_info info) {
	if (!info) {
		return nullptr;
	}
	auto &function_info = GetCScalarFunctionInfo(info);
	return function_info.bind_data.bind_data;
}

void sparcdb_scalar_function_get_client_context(sparcdb_bind_info info, sparcdb_client_context *out_context) {
	if (!info || !out_context) {
		return;
	}
	auto &bind_info = GetCScalarFunctionBindInfo(info);
	auto wrapper = new sparcdb::CClientContextWrapper(bind_info.context);
	*out_context = reinterpret_cast<sparcdb_client_context>(wrapper);
}

void sparcdb_scalar_function_set_error(sparcdb_function_info info, const char *error) {
	if (!info || !error) {
		return;
	}
	auto &scalar_function = sparcdb::GetCScalarFunctionInfo(info);
	scalar_function.error = error;
	scalar_function.success = false;
}

void sparcdb_scalar_function_bind_set_error(sparcdb_bind_info info, const char *error) {
	if (!info || !error) {
		return;
	}
	auto &bind_info = GetCScalarFunctionBindInfo(info);
	bind_info.error = error;
	bind_info.success = false;
}

void sparcdb_scalar_function_set_extra_info(sparcdb_scalar_function function, void *extra_info,
                                           sparcdb_delete_callback_t destroy) {
	if (!function || !extra_info) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	auto &info = scalar_function.function_info->Cast<sparcdb::CScalarFunctionInfo>();
	info.extra_info = reinterpret_cast<sparcdb_function_info>(extra_info);
	info.delete_callback = destroy;
}

void sparcdb_scalar_function_set_bind(sparcdb_scalar_function scalar_function, sparcdb_scalar_function_bind_t bind) {
	if (!scalar_function || !bind) {
		return;
	}
	auto &sf = GetCScalarFunction(scalar_function);
	auto &info = sf.function_info->Cast<sparcdb::CScalarFunctionInfo>();
	info.bind = bind;
}

void sparcdb_scalar_function_set_bind_data(sparcdb_bind_info info, void *bind_data, sparcdb_delete_callback_t destroy) {
	if (!info) {
		return;
	}
	auto &bind_info = GetCScalarFunctionBindInfo(info);
	bind_info.bind_data.bind_data = bind_data;
	bind_info.bind_data.delete_callback = destroy;
}

void sparcdb_scalar_function_set_function(sparcdb_scalar_function function, sparcdb_scalar_function_t execute_func) {
	if (!function || !execute_func) {
		return;
	}
	auto &scalar_function = GetCScalarFunction(function);
	auto &info = scalar_function.function_info->Cast<sparcdb::CScalarFunctionInfo>();
	info.function = execute_func;
}

sparcdb_state sparcdb_register_scalar_function(sparcdb_connection connection, sparcdb_scalar_function function) {
	if (!connection || !function) {
		return SparcDBError;
	}
	auto &scalar_function = GetCScalarFunction(function);
	sparcdb::ScalarFunctionSet set(scalar_function.name);
	set.AddFunction(scalar_function);
	return sparcdb_register_scalar_function_set(connection, reinterpret_cast<sparcdb_scalar_function_set>(&set));
}

sparcdb_scalar_function_set sparcdb_create_scalar_function_set(const char *name) {
	if (!name || !*name) {
		return nullptr;
	}
	auto function = new sparcdb::ScalarFunctionSet(name);
	return reinterpret_cast<sparcdb_scalar_function_set>(function);
}

void sparcdb_destroy_scalar_function_set(sparcdb_scalar_function_set *set) {
	if (set && *set) {
		auto scalar_function_set = reinterpret_cast<sparcdb::ScalarFunctionSet *>(*set);
		delete scalar_function_set;
		*set = nullptr;
	}
}

sparcdb_state sparcdb_add_scalar_function_to_set(sparcdb_scalar_function_set set, sparcdb_scalar_function function) {
	if (!set || !function) {
		return SparcDBError;
	}
	auto &scalar_function_set = GetCScalarFunctionSet(set);
	auto &scalar_function = GetCScalarFunction(function);
	scalar_function_set.AddFunction(scalar_function);
	return SparcDBSuccess;
}

sparcdb_state sparcdb_register_scalar_function_set(sparcdb_connection connection, sparcdb_scalar_function_set set) {
	if (!connection || !set) {
		return SparcDBError;
	}
	auto &scalar_function_set = GetCScalarFunctionSet(set);
	for (idx_t idx = 0; idx < scalar_function_set.Size(); idx++) {
		auto &scalar_function = scalar_function_set.GetFunctionReferenceByOffset(idx);
		auto &info = scalar_function.function_info->Cast<sparcdb::CScalarFunctionInfo>();

		if (scalar_function.name.empty() || !info.function) {
			return SparcDBError;
		}
		if (sparcdb::TypeVisitor::Contains(scalar_function.return_type, sparcdb::LogicalTypeId::INVALID) ||
		    sparcdb::TypeVisitor::Contains(scalar_function.return_type, sparcdb::LogicalTypeId::ANY)) {
			return SparcDBError;
		}
		for (const auto &argument : scalar_function.arguments) {
			if (sparcdb::TypeVisitor::Contains(argument, sparcdb::LogicalTypeId::INVALID)) {
				return SparcDBError;
			}
		}
	}

	try {
		auto con = reinterpret_cast<sparcdb::Connection *>(connection);
		con->context->RunFunctionInTransaction([&]() {
			auto &catalog = sparcdb::Catalog::GetSystemCatalog(*con->context);
			sparcdb::CreateScalarFunctionInfo sf_info(scalar_function_set);
			catalog.CreateFunction(*con->context, sf_info);
		});
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}
