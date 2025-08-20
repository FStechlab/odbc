//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_table_function_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_function_info.hpp"
#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

struct CreateTableFunctionInfo : public CreateFunctionInfo {
	SPARCDB_API explicit CreateTableFunctionInfo(TableFunction function);
	SPARCDB_API explicit CreateTableFunctionInfo(TableFunctionSet set);

	//! The table functions
	TableFunctionSet functions;

public:
	SPARCDB_API unique_ptr<CreateInfo> Copy() const override;
	SPARCDB_API unique_ptr<AlterInfo> GetAlterInfo() const override;
};

} // namespace sparcdb
