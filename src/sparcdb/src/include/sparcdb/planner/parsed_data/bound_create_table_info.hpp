//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/planner/parsed_data/bound_create_table_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_table_info.hpp"
#include "sparcdb/planner/bound_constraint.hpp"
#include "sparcdb/planner/expression.hpp"
#include "sparcdb/planner/logical_operator.hpp"
#include "sparcdb/storage/table/persistent_table_data.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/catalog/catalog_entry/table_column_type.hpp"
#include "sparcdb/catalog/catalog_entry/column_dependency_manager.hpp"
#include "sparcdb/catalog/dependency_list.hpp"
#include "sparcdb/storage/table_storage_info.hpp"

namespace sparcdb {
class CatalogEntry;

struct BoundCreateTableInfo {
	explicit BoundCreateTableInfo(SchemaCatalogEntry &schema, unique_ptr<CreateInfo> base_p)
	    : schema(schema), base(std::move(base_p)) {
		D_ASSERT(base);
	}

	//! The schema to create the table in
	SchemaCatalogEntry &schema;
	//! The base CreateInfo object
	unique_ptr<CreateInfo> base;
	//! Column dependency manager of the table
	ColumnDependencyManager column_dependency_manager;
	//! List of constraints on the table
	vector<unique_ptr<Constraint>> constraints;
	//! Dependents of the table (in e.g. default values)
	LogicalDependencyList dependencies;
	//! The existing table data on disk (if any)
	unique_ptr<PersistentTableData> data;
	//! CREATE TABLE from QUERY
	unique_ptr<LogicalOperator> query;
	//! Indexes created by this table
	vector<IndexStorageInfo> indexes;

	CreateTableInfo &Base() {
		D_ASSERT(base);
		return base->Cast<CreateTableInfo>();
	}
};

} // namespace sparcdb
