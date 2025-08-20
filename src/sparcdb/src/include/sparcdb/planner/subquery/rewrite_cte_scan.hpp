//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/planner/subquery/rewrite_cte_scan.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/column_binding_map.hpp"
#include "sparcdb/planner/logical_operator.hpp"

namespace sparcdb {

//! Helper class to rewrite correlated cte scans within a single LogicalOperator
class RewriteCTEScan : public LogicalOperatorVisitor {
public:
	RewriteCTEScan(idx_t table_index, const vector<CorrelatedColumnInfo> &correlated_columns);

	void VisitOperator(LogicalOperator &op) override;

private:
	idx_t table_index;
	const vector<CorrelatedColumnInfo> &correlated_columns;
};

} // namespace sparcdb
