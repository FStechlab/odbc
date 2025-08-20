#include "sparcdb/common/assert.hpp"
#include "sparcdb/common/exception.hpp"

namespace sparcdb {

void SparcDBAssertInternal(bool condition, const char *condition_name, const char *file, int linenr) {
#ifdef DISABLE_ASSERTIONS
	return;
#endif
	if (condition) {
		return;
	}
	throw InternalException("Assertion triggered in file \"%s\" on line %d: %s", file, linenr, condition_name);
}

} // namespace sparcdb
