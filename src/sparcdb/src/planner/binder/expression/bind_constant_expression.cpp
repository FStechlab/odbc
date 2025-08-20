#include "sparcdb/parser/expression/constant_expression.hpp"
#include "sparcdb/planner/expression/bound_constant_expression.hpp"
#include "sparcdb/planner/expression_binder.hpp"

namespace sparcdb {

BindResult ExpressionBinder::BindExpression(ConstantExpression &expr, idx_t depth) {
	return BindResult(make_uniq<BoundConstantExpression>(expr.value));
}

} // namespace sparcdb
