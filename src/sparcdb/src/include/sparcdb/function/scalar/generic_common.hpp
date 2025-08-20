//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/scalar/generic_common.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/function/function_set.hpp"
#include "sparcdb/function/built_in_functions.hpp"
#include "sparcdb/common/serializer/serializer.hpp"
#include "sparcdb/common/serializer/deserializer.hpp"

namespace sparcdb {
class BoundFunctionExpression;

struct ConstantOrNull {
	static unique_ptr<FunctionData> Bind(Value value);
	static bool IsConstantOrNull(BoundFunctionExpression &expr, const Value &val);
};

struct ExportAggregateFunctionBindData : public FunctionData {
	unique_ptr<BoundAggregateExpression> aggregate;
	explicit ExportAggregateFunctionBindData(unique_ptr<Expression> aggregate_p);
	unique_ptr<FunctionData> Copy() const override;
	bool Equals(const FunctionData &other_p) const override;
};

struct ExportAggregateFunction {
	static unique_ptr<BoundAggregateExpression> Bind(unique_ptr<BoundAggregateExpression> child_aggregate);
};

} // namespace sparcdb
