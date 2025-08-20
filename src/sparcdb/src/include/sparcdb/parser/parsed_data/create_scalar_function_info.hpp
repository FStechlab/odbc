//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_scalar_function_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_function_info.hpp"
#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

struct CreateScalarFunctionInfo : public CreateFunctionInfo {
	SPARCDB_API explicit CreateScalarFunctionInfo(ScalarFunction function);
	SPARCDB_API explicit CreateScalarFunctionInfo(ScalarFunctionSet set);

	ScalarFunctionSet functions;

public:
	SPARCDB_API unique_ptr<CreateInfo> Copy() const override;
	SPARCDB_API unique_ptr<AlterInfo> GetAlterInfo() const override;
};

} // namespace sparcdb
