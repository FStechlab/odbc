//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/catalog/catalog_entry/function_entry.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/catalog/standard_entry.hpp"
#include "sparcdb/parser/parsed_data/create_function_info.hpp"

namespace sparcdb {

//! A function in the catalog
class FunctionEntry : public StandardEntry {
public:
	FunctionEntry(CatalogType type, Catalog &catalog, SchemaCatalogEntry &schema, CreateFunctionInfo &info)
	    : StandardEntry(type, schema, catalog, info.name) {
		descriptions = std::move(info.descriptions);
		alias_of = std::move(info.alias_of);
		this->dependencies = info.dependencies;
		this->internal = info.internal;
	}

	string alias_of;
	vector<FunctionDescription> descriptions;
};
} // namespace sparcdb
