//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/planner/constraints/bound_check_constraint.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/unordered_set.hpp"
#include "sparcdb/planner/bound_constraint.hpp"
#include "sparcdb/planner/expression.hpp"
#include "sparcdb/common/index_map.hpp"

namespace sparcdb {

//! The CheckConstraint contains an expression that must evaluate to TRUE for
//! every row in a table
class BoundCheckConstraint : public BoundConstraint {
public:
	static constexpr const ConstraintType TYPE = ConstraintType::CHECK;

public:
	BoundCheckConstraint() : BoundConstraint(ConstraintType::CHECK) {
	}

	//! The expression
	unique_ptr<Expression> expression;
	//! The columns used by the CHECK constraint
	physical_index_set_t bound_columns;
};

} // namespace sparcdb
