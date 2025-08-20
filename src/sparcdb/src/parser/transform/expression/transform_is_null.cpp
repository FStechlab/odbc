#include "sparcdb/common/exception.hpp"
#include "sparcdb/parser/expression/operator_expression.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<ParsedExpression> Transformer::TransformNullTest(sparcdb_libpgquery::PGNullTest &root) {
	auto arg = TransformExpression(PGPointerCast<sparcdb_libpgquery::PGNode>(root.arg));
	if (root.argisrow) {
		throw NotImplementedException("IS NULL argisrow");
	}
	ExpressionType expr_type = (root.nulltesttype == sparcdb_libpgquery::PG_IS_NULL)
	                               ? ExpressionType::OPERATOR_IS_NULL
	                               : ExpressionType::OPERATOR_IS_NOT_NULL;

	auto result = make_uniq<OperatorExpression>(expr_type, std::move(arg));
	SetQueryLocation(*result, root.location);
	return std::move(result);
}

} // namespace sparcdb
