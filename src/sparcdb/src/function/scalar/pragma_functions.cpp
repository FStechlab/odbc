#include "sparcdb/function/pragma/pragma_functions.hpp"

namespace sparcdb {

void BuiltinFunctions::RegisterPragmaFunctions() {
	Register<PragmaQueries>();
	Register<PragmaFunctions>();
}

} // namespace sparcdb
