//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_copy_function_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_info.hpp"
#include "sparcdb/function/copy_function.hpp"

namespace sparcdb {

struct CreateCopyFunctionInfo : public CreateInfo {
	SPARCDB_API explicit CreateCopyFunctionInfo(CopyFunction function);

	//! Function name
	string name;
	//! The table function
	CopyFunction function;

public:
	unique_ptr<CreateInfo> Copy() const override;
};

} // namespace sparcdb
