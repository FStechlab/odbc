#include "sparcdb/parser/transformer.hpp"
#include "sparcdb/parser/expression/operator_expression.hpp"

namespace sparcdb {

unique_ptr<ParsedExpression> Transformer::TransformGroupingFunction(sparcdb_libpgquery::PGGroupingFunc &grouping) {
	auto op = make_uniq<OperatorExpression>(ExpressionType::GROUPING_FUNCTION);
	for (auto node = grouping.args->head; node; node = node->next) {
		auto n = PGPointerCast<sparcdb_libpgquery::PGNode>(node->data.ptr_value);
		op->children.push_back(TransformExpression(n));
	}
	SetQueryLocation(*op, grouping.location);
	return std::move(op);
}

} // namespace sparcdb
