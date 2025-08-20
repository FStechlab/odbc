//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_table_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_info.hpp"
#include "sparcdb/common/unordered_set.hpp"
#include "sparcdb/parser/column_definition.hpp"
#include "sparcdb/parser/constraint.hpp"
#include "sparcdb/parser/statement/select_statement.hpp"
#include "sparcdb/catalog/catalog_entry/column_dependency_manager.hpp"
#include "sparcdb/parser/column_list.hpp"

namespace sparcdb {
class SchemaCatalogEntry;

struct CreateTableInfo : public CreateInfo {
	SPARCDB_API CreateTableInfo();
	SPARCDB_API CreateTableInfo(string catalog, string schema, string name);
	SPARCDB_API CreateTableInfo(SchemaCatalogEntry &schema, string name);

	//! Table name to insert to
	string table;
	//! List of columns of the table
	ColumnList columns;
	//! List of constraints on the table
	vector<unique_ptr<Constraint>> constraints;
	//! CREATE TABLE as QUERY
	unique_ptr<SelectStatement> query;

public:
	SPARCDB_API unique_ptr<CreateInfo> Copy() const override;

	SPARCDB_API void Serialize(Serializer &serializer) const override;
	SPARCDB_API static unique_ptr<CreateInfo> Deserialize(Deserializer &deserializer);

	string ToString() const override;
};

} // namespace sparcdb
