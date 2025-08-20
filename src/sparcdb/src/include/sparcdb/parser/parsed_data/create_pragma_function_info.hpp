//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_pragma_function_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_function_info.hpp"
#include "sparcdb/function/pragma_function.hpp"
#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

struct CreatePragmaFunctionInfo : public CreateFunctionInfo {
	SPARCDB_API explicit CreatePragmaFunctionInfo(PragmaFunction function);
	SPARCDB_API CreatePragmaFunctionInfo(string name, PragmaFunctionSet functions);

	PragmaFunctionSet functions;

public:
	SPARCDB_API unique_ptr<CreateInfo> Copy() const override;
};

} // namespace sparcdb
