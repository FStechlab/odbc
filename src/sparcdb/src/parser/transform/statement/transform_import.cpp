#include "sparcdb/parser/statement/pragma_statement.hpp"
#include "sparcdb/parser/transformer.hpp"
#include "sparcdb/parser/expression/constant_expression.hpp"

namespace sparcdb {

unique_ptr<PragmaStatement> Transformer::TransformImport(sparcdb_libpgquery::PGImportStmt &stmt) {
	auto result = make_uniq<PragmaStatement>();
	result->info->name = "import_database";
	result->info->parameters.emplace_back(make_uniq<ConstantExpression>(Value(stmt.filename)));
	return result;
}

} // namespace sparcdb
