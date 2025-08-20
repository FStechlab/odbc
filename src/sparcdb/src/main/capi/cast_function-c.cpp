#include "sparcdb/common/type_visitor.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/helper.hpp"
#include "sparcdb/common/operator/cast_operators.hpp"
#include "sparcdb/function/cast/cast_function_set.hpp"
#include "sparcdb/main/capi/capi_internal.hpp"

namespace sparcdb {
struct CCastExecuteInfo {
	CastParameters &parameters;
	string error_message;

	explicit CCastExecuteInfo(CastParameters &parameters) : parameters(parameters), error_message() {
	}
};

struct CCastFunction {
	unique_ptr<LogicalType> source_type;
	unique_ptr<LogicalType> target_type;
	int64_t implicit_cast_cost = -1;

	sparcdb_cast_function_t function;
	sparcdb_function_info extra_info = nullptr;
	sparcdb_delete_callback_t delete_callback = nullptr;
};

struct CCastFunctionUserData {

	sparcdb_function_info data_ptr = nullptr;
	sparcdb_delete_callback_t delete_callback = nullptr;

	CCastFunctionUserData(sparcdb_function_info data_ptr_p, sparcdb_delete_callback_t delete_callback_p)
	    : data_ptr(data_ptr_p), delete_callback(delete_callback_p) {
	}

	~CCastFunctionUserData() {
		if (data_ptr && delete_callback) {
			delete_callback(data_ptr);
		}
		data_ptr = nullptr;
		delete_callback = nullptr;
	}
};

struct CCastFunctionData final : public BoundCastData {
	sparcdb_cast_function_t function;
	shared_ptr<CCastFunctionUserData> extra_info;

	explicit CCastFunctionData(sparcdb_cast_function_t function_p, shared_ptr<CCastFunctionUserData> extra_info_p)
	    : function(function_p), extra_info(std::move(extra_info_p)) {
	}

	unique_ptr<BoundCastData> Copy() const override {
		return make_uniq<CCastFunctionData>(function, extra_info);
	}
};

static bool CAPICastFunction(Vector &input, Vector &output, idx_t count, CastParameters &parameters) {

	const auto is_const = input.GetVectorType() == VectorType::CONSTANT_VECTOR;
	input.Flatten(count);

	CCastExecuteInfo exec_info(parameters);
	const auto &data = parameters.cast_data->Cast<CCastFunctionData>();

	auto c_input = reinterpret_cast<sparcdb_vector>(&input);
	auto c_output = reinterpret_cast<sparcdb_vector>(&output);
	auto c_info = reinterpret_cast<sparcdb_function_info>(&exec_info);

	const auto success = data.function(c_info, count, c_input, c_output);

	if (!success) {
		HandleCastError::AssignError(exec_info.error_message, parameters);
	}

	if (is_const && count == 1 && (success || !parameters.strict)) {
		output.SetVectorType(VectorType::CONSTANT_VECTOR);
	}

	return success;
}

} // namespace sparcdb

sparcdb_cast_function sparcdb_create_cast_function() {
	const auto function = new sparcdb::CCastFunction();
	return reinterpret_cast<sparcdb_cast_function>(function);
}

void sparcdb_cast_function_set_source_type(sparcdb_cast_function cast_function, sparcdb_logical_type source_type) {
	if (!cast_function || !source_type) {
		return;
	}
	const auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(source_type));
	auto &cast = *(reinterpret_cast<sparcdb::CCastFunction *>(cast_function));
	cast.source_type = sparcdb::make_uniq<sparcdb::LogicalType>(logical_type);
}

void sparcdb_cast_function_set_target_type(sparcdb_cast_function cast_function, sparcdb_logical_type target_type) {
	if (!cast_function || !target_type) {
		return;
	}
	const auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(target_type));
	auto &cast = *(reinterpret_cast<sparcdb::CCastFunction *>(cast_function));
	cast.target_type = sparcdb::make_uniq<sparcdb::LogicalType>(logical_type);
}

void sparcdb_cast_function_set_implicit_cast_cost(sparcdb_cast_function cast_function, int64_t cost) {
	if (!cast_function) {
		return;
	}
	auto &custom_type = *(reinterpret_cast<sparcdb::CCastFunction *>(cast_function));
	custom_type.implicit_cast_cost = cost;
}

void sparcdb_cast_function_set_function(sparcdb_cast_function cast_function, sparcdb_cast_function_t function) {
	if (!cast_function || !function) {
		return;
	}
	auto &cast = *(reinterpret_cast<sparcdb::CCastFunction *>(cast_function));
	cast.function = function;
}

sparcdb_cast_mode sparcdb_cast_function_get_cast_mode(sparcdb_function_info info) {
	const auto &cast_info = *reinterpret_cast<sparcdb::CCastExecuteInfo *>(info);
	return cast_info.parameters.error_message == nullptr ? SPARCDB_CAST_NORMAL : SPARCDB_CAST_TRY;
}

void sparcdb_cast_function_set_error(sparcdb_function_info info, const char *error) {
	auto &cast_info = *reinterpret_cast<sparcdb::CCastExecuteInfo *>(info);
	cast_info.error_message = error;
}

void sparcdb_cast_function_set_row_error(sparcdb_function_info info, const char *error, idx_t row, sparcdb_vector output) {
	auto &cast_info = *reinterpret_cast<sparcdb::CCastExecuteInfo *>(info);
	cast_info.error_message = error;
	if (!output) {
		return;
	}
	auto &output_vector = *reinterpret_cast<sparcdb::Vector *>(output);
	sparcdb::FlatVector::SetNull(output_vector, row, true);
}

void sparcdb_cast_function_set_extra_info(sparcdb_cast_function cast_function, void *extra_info,
                                         sparcdb_delete_callback_t destroy) {
	if (!cast_function || !extra_info) {
		return;
	}
	auto &cast = *reinterpret_cast<sparcdb::CCastFunction *>(cast_function);
	cast.extra_info = static_cast<sparcdb_function_info>(extra_info);
	cast.delete_callback = destroy;
}

void *sparcdb_cast_function_get_extra_info(sparcdb_function_info info) {
	if (!info) {
		return nullptr;
	}
	auto &cast_info = *reinterpret_cast<sparcdb::CCastExecuteInfo *>(info);
	auto &cast_data = cast_info.parameters.cast_data->Cast<sparcdb::CCastFunctionData>();
	return cast_data.extra_info->data_ptr;
}

sparcdb_state sparcdb_register_cast_function(sparcdb_connection connection, sparcdb_cast_function cast_function) {
	if (!connection || !cast_function) {
		return SparcDBError;
	}
	auto &cast = *reinterpret_cast<sparcdb::CCastFunction *>(cast_function);
	if (!cast.source_type || !cast.target_type || !cast.function) {
		return SparcDBError;
	}

	const auto &source_type = *cast.source_type;
	const auto &target_type = *cast.target_type;

	if (sparcdb::TypeVisitor::Contains(source_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(source_type, sparcdb::LogicalTypeId::ANY)) {
		return SparcDBError;
	}

	if (sparcdb::TypeVisitor::Contains(target_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(target_type, sparcdb::LogicalTypeId::ANY)) {
		return SparcDBError;
	}

	try {
		const auto con = reinterpret_cast<sparcdb::Connection *>(connection);
		con->context->RunFunctionInTransaction([&]() {
			auto &config = sparcdb::DBConfig::GetConfig(*con->context);
			auto &casts = config.GetCastFunctions();

			auto extra_info =
			    sparcdb::make_shared_ptr<sparcdb::CCastFunctionUserData>(cast.extra_info, cast.delete_callback);
			auto cast_data = sparcdb::make_uniq<sparcdb::CCastFunctionData>(cast.function, std::move(extra_info));
			sparcdb::BoundCastInfo cast_info(sparcdb::CAPICastFunction, std::move(cast_data));
			casts.RegisterCastFunction(source_type, target_type, std::move(cast_info), cast.implicit_cast_cost);
		});
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}

void sparcdb_destroy_cast_function(sparcdb_cast_function *cast_function) {
	if (!cast_function || !*cast_function) {
		return;
	}
	const auto function = reinterpret_cast<sparcdb::CCastFunction *>(*cast_function);
	delete function;
	*cast_function = nullptr;
}
