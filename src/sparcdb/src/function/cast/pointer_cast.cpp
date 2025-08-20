#include "sparcdb/function/cast/default_casts.hpp"
#include "sparcdb/function/cast/vector_cast_helpers.hpp"

namespace sparcdb {

BoundCastInfo DefaultCasts::PointerCastSwitch(BindCastInput &input, const LogicalType &source,
                                              const LogicalType &target) {
	// now switch on the result type
	switch (target.id()) {
	case LogicalTypeId::VARCHAR:
		// pointer to varchar
		return BoundCastInfo(&VectorCastHelpers::StringCast<uintptr_t, sparcdb::CastFromPointer>);
	default:
		return nullptr;
	}
}

} // namespace sparcdb
