//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/constraints/foreign_key_constraint.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/constraint.hpp"
#include "sparcdb/common/vector.hpp"

namespace sparcdb {

class ForeignKeyConstraint : public Constraint {
public:
	static constexpr const ConstraintType TYPE = ConstraintType::FOREIGN_KEY;

public:
	SPARCDB_API ForeignKeyConstraint(vector<string> pk_columns, vector<string> fk_columns, ForeignKeyInfo info);

	//! The set of main key table's columns
	vector<string> pk_columns;
	//! The set of foreign key table's columns
	vector<string> fk_columns;
	ForeignKeyInfo info;

public:
	SPARCDB_API string ToString() const override;

	SPARCDB_API unique_ptr<Constraint> Copy() const override;

	SPARCDB_API void Serialize(Serializer &serializer) const override;
	SPARCDB_API static unique_ptr<Constraint> Deserialize(Deserializer &deserializer);

private:
	ForeignKeyConstraint();
};

} // namespace sparcdb
