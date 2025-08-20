#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/vector_operations/vector_operations.hpp"
#include "core_functions/aggregate/regression_functions.hpp"
#include "sparcdb/planner/expression/bound_aggregate_expression.hpp"
#include "core_functions/aggregate/regression/regr_count.hpp"
#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

AggregateFunction RegrCountFun::GetFunction() {
	auto regr_count = AggregateFunction::BinaryAggregate<size_t, double, double, uint32_t, RegrCountFunction>(
	    LogicalType::DOUBLE, LogicalType::DOUBLE, LogicalType::UINTEGER);
	regr_count.name = "regr_count";
	regr_count.null_handling = FunctionNullHandling::SPECIAL_HANDLING;
	return regr_count;
}

} // namespace sparcdb
