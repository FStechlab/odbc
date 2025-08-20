#include "sparcdb/parser/transformer.hpp"
#include "sparcdb/parser/statement/detach_statement.hpp"
#include "sparcdb/parser/expression/constant_expression.hpp"
#include "sparcdb/common/string_util.hpp"

namespace sparcdb {

unique_ptr<DetachStatement> Transformer::TransformDetach(sparcdb_libpgquery::PGDetachStmt &stmt) {
	auto result = make_uniq<DetachStatement>();
	auto info = make_uniq<DetachInfo>();
	info->name = stmt.db_name;
	info->if_not_found = TransformOnEntryNotFound(stmt.missing_ok);

	result->info = std::move(info);
	return result;
}

} // namespace sparcdb
