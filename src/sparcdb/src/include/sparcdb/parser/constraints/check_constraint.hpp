//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/constraints/check_constraint.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/string_util.hpp"
#include "sparcdb/parser/constraint.hpp"
#include "sparcdb/parser/parsed_expression.hpp"

namespace sparcdb {

//! The CheckConstraint contains an expression that must evaluate to TRUE for
//! every row in a table
class CheckConstraint : public Constraint {
public:
	static constexpr const ConstraintType TYPE = ConstraintType::CHECK;

public:
	SPARCDB_API explicit CheckConstraint(unique_ptr<ParsedExpression> expression);

	unique_ptr<ParsedExpression> expression;

public:
	SPARCDB_API string ToString() const override;

	SPARCDB_API unique_ptr<Constraint> Copy() const override;

	SPARCDB_API void Serialize(Serializer &serializer) const override;
	SPARCDB_API static unique_ptr<Constraint> Deserialize(Deserializer &deserializer);
};

} // namespace sparcdb
