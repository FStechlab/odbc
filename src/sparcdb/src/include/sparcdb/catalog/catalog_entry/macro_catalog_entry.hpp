//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/catalog/catalog_entry/macro_catalog_entry.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/catalog/catalog_set.hpp"
#include "sparcdb/catalog/catalog_entry/function_entry.hpp"
#include "sparcdb/function/macro_function.hpp"
#include "sparcdb/parser/parsed_data/create_macro_info.hpp"
#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

//! A macro function in the catalog
class MacroCatalogEntry : public FunctionEntry {
public:
	MacroCatalogEntry(Catalog &catalog, SchemaCatalogEntry &schema, CreateMacroInfo &info);

	//! The macro function
	vector<unique_ptr<MacroFunction>> macros;

public:
	unique_ptr<CreateInfo> GetInfo() const override;

	string ToSQL() const override;
};

} // namespace sparcdb
