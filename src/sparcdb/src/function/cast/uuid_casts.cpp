#include "sparcdb/function/cast/default_casts.hpp"
#include "sparcdb/common/operator/cast_operators.hpp"
#include "sparcdb/function/cast/vector_cast_helpers.hpp"

namespace sparcdb {

BoundCastInfo DefaultCasts::UUIDCastSwitch(BindCastInput &input, const LogicalType &source, const LogicalType &target) {
	// now switch on the result type
	switch (target.id()) {
	case LogicalTypeId::VARCHAR:
		// uuid to varchar
		return BoundCastInfo(&VectorCastHelpers::StringCast<hugeint_t, sparcdb::CastFromUUID>);
	default:
		return TryVectorNullCast;
	}
}

} // namespace sparcdb
