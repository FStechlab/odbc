#include "sparcdb/common/exception.hpp"
#include "sparcdb/parser/expression/lambda_expression.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<ParsedExpression> Transformer::TransformLambda(sparcdb_libpgquery::PGLambdaFunction &node) {
	D_ASSERT(node.lhs);
	D_ASSERT(node.rhs);

	auto parameters = TransformStringList(node.lhs);
	auto rhs = TransformExpression(node.rhs);
	D_ASSERT(!parameters.empty());
	D_ASSERT(rhs);
	auto result = make_uniq<LambdaExpression>(std::move(parameters), std::move(rhs));
	SetQueryLocation(*result, node.location);
	return std::move(result);
}

unique_ptr<ParsedExpression> Transformer::TransformSingleArrow(sparcdb_libpgquery::PGSingleArrowFunction &node) {
	D_ASSERT(node.lhs);
	D_ASSERT(node.rhs);

	auto lhs = TransformExpression(node.lhs);
	auto rhs = TransformExpression(node.rhs);
	D_ASSERT(lhs);
	D_ASSERT(rhs);
	auto result = make_uniq<LambdaExpression>(std::move(lhs), std::move(rhs));
	SetQueryLocation(*result, node.location);
	return std::move(result);
}

} // namespace sparcdb
