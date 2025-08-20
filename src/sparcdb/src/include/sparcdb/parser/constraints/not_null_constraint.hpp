//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/constraints/not_null_constraint.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/constraint.hpp"

namespace sparcdb {

class NotNullConstraint : public Constraint {
public:
	static constexpr const ConstraintType TYPE = ConstraintType::NOT_NULL;

public:
	SPARCDB_API explicit NotNullConstraint(LogicalIndex index);
	SPARCDB_API ~NotNullConstraint() override;

	//! Column index this constraint pertains to
	LogicalIndex index;

public:
	SPARCDB_API string ToString() const override;

	SPARCDB_API unique_ptr<Constraint> Copy() const override;

	SPARCDB_API void Serialize(Serializer &serializer) const override;
	SPARCDB_API static unique_ptr<Constraint> Deserialize(Deserializer &deserializer);
};

} // namespace sparcdb
