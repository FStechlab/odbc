#include "sparcdb/optimizer/statistics_propagator.hpp"
#include "sparcdb/planner/expression/bound_constant_expression.hpp"
#include "sparcdb/storage/statistics/distinct_statistics.hpp"
#include "sparcdb/storage/statistics/list_stats.hpp"
#include "sparcdb/storage/statistics/struct_stats.hpp"

namespace sparcdb {

unique_ptr<BaseStatistics> StatisticsPropagator::StatisticsFromValue(const Value &input) {
	return BaseStatistics::FromConstant(input).ToUnique();
}

unique_ptr<BaseStatistics> StatisticsPropagator::PropagateExpression(BoundConstantExpression &constant,
                                                                     unique_ptr<Expression> &expr_ptr) {
	return StatisticsFromValue(constant.value);
}

} // namespace sparcdb
