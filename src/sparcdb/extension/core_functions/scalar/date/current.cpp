#include "core_functions/scalar/date_functions.hpp"
#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/operator/cast_operators.hpp"
#include "sparcdb/common/types/timestamp.hpp"
#include "sparcdb/common/vector_operations/vector_operations.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/planner/expression/bound_function_expression.hpp"
#include "sparcdb/transaction/meta_transaction.hpp"
#include "sparcdb/planner/expression/bound_cast_expression.hpp"

namespace sparcdb {

static timestamp_t GetTransactionTimestamp(ExpressionState &state) {
	return MetaTransaction::Get(state.GetContext()).start_timestamp;
}

static void CurrentTimestampFunction(DataChunk &input, ExpressionState &state, Vector &result) {
	D_ASSERT(input.ColumnCount() == 0);
	auto ts = GetTransactionTimestamp(state);
	auto val = Value::TIMESTAMPTZ(timestamp_tz_t(ts));
	result.Reference(val);
}

ScalarFunction GetCurrentTimestampFun::GetFunction() {
	ScalarFunction current_timestamp({}, LogicalType::TIMESTAMP_TZ, CurrentTimestampFunction);
	current_timestamp.stability = FunctionStability::CONSISTENT_WITHIN_QUERY;
	return current_timestamp;
}

} // namespace sparcdb
