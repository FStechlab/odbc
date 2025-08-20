#include "sparcdb/parser/statement/call_statement.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<CallStatement> Transformer::TransformCall(sparcdb_libpgquery::PGCallStmt &stmt) {
	auto result = make_uniq<CallStatement>();
	result->function = TransformFuncCall(*PGPointerCast<sparcdb_libpgquery::PGFuncCall>(stmt.func));
	return result;
}

} // namespace sparcdb
