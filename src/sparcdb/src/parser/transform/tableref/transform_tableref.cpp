#include "sparcdb/common/exception.hpp"
#include "sparcdb/parser/tableref.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<TableRef> Transformer::TransformTableRefNode(sparcdb_libpgquery::PGNode &n) {
	auto stack_checker = StackCheck();

	switch (n.type) {
	case sparcdb_libpgquery::T_PGRangeVar:
		return TransformRangeVar(PGCast<sparcdb_libpgquery::PGRangeVar>(n));
	case sparcdb_libpgquery::T_PGJoinExpr:
		return TransformJoin(PGCast<sparcdb_libpgquery::PGJoinExpr>(n));
	case sparcdb_libpgquery::T_PGRangeSubselect:
		return TransformRangeSubselect(PGCast<sparcdb_libpgquery::PGRangeSubselect>(n));
	case sparcdb_libpgquery::T_PGRangeFunction:
		return TransformRangeFunction(PGCast<sparcdb_libpgquery::PGRangeFunction>(n));
	case sparcdb_libpgquery::T_PGPivotExpr:
		return TransformPivot(PGCast<sparcdb_libpgquery::PGPivotExpr>(n));
	default:
		throw NotImplementedException("From Type %d not supported", n.type);
	}
}

} // namespace sparcdb
