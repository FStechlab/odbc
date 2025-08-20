//===----------------------------------------------------------------------===//
//                         SparcDB
//
// core_functions_extension.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb.hpp"

namespace sparcdb {

class CoreFunctionsExtension : public Extension {
public:
	void Load(SparcDB &db) override;
	std::string Name() override;
	std::string Version() const override;
};

} // namespace sparcdb
