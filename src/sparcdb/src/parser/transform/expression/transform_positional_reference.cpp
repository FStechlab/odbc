#include "sparcdb/common/exception.hpp"
#include "sparcdb/parser/transformer.hpp"
#include "sparcdb/parser/expression/positional_reference_expression.hpp"

namespace sparcdb {

unique_ptr<ParsedExpression> Transformer::TransformPositionalReference(sparcdb_libpgquery::PGPositionalReference &node) {
	if (node.position <= 0) {
		throw ParserException("Positional reference node needs to be >= 1");
	}
	auto result = make_uniq<PositionalReferenceExpression>(NumericCast<idx_t>(node.position));
	SetQueryLocation(*result, node.location);
	return std::move(result);
}

} // namespace sparcdb
