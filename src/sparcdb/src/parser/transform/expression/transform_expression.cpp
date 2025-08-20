#include "sparcdb/common/exception.hpp"
#include "sparcdb/parser/expression/default_expression.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<ParsedExpression> Transformer::TransformResTarget(sparcdb_libpgquery::PGResTarget &root) {
	auto expr = TransformExpression(root.val);
	if (!expr) {
		return nullptr;
	}
	if (root.name) {
		expr->SetAlias(root.name);
	}
	return expr;
}

unique_ptr<ParsedExpression> Transformer::TransformNamedArg(sparcdb_libpgquery::PGNamedArgExpr &root) {

	auto expr = TransformExpression(PGPointerCast<sparcdb_libpgquery::PGNode>(root.arg));
	if (root.name) {
		expr->SetAlias(root.name);
	}
	return expr;
}

unique_ptr<ParsedExpression> Transformer::TransformExpression(sparcdb_libpgquery::PGNode &node) {

	auto stack_checker = StackCheck();

	switch (node.type) {
	case sparcdb_libpgquery::T_PGColumnRef:
		return TransformColumnRef(PGCast<sparcdb_libpgquery::PGColumnRef>(node));
	case sparcdb_libpgquery::T_PGAConst:
		return TransformConstant(PGCast<sparcdb_libpgquery::PGAConst>(node));
	case sparcdb_libpgquery::T_PGAExpr:
		return TransformAExpr(PGCast<sparcdb_libpgquery::PGAExpr>(node));
	case sparcdb_libpgquery::T_PGFuncCall:
		return TransformFuncCall(PGCast<sparcdb_libpgquery::PGFuncCall>(node));
	case sparcdb_libpgquery::T_PGBoolExpr:
		return TransformBoolExpr(PGCast<sparcdb_libpgquery::PGBoolExpr>(node));
	case sparcdb_libpgquery::T_PGTypeCast:
		return TransformTypeCast(PGCast<sparcdb_libpgquery::PGTypeCast>(node));
	case sparcdb_libpgquery::T_PGCaseExpr:
		return TransformCase(PGCast<sparcdb_libpgquery::PGCaseExpr>(node));
	case sparcdb_libpgquery::T_PGSubLink:
		return TransformSubquery(PGCast<sparcdb_libpgquery::PGSubLink>(node));
	case sparcdb_libpgquery::T_PGCoalesceExpr:
		return TransformCoalesce(PGCast<sparcdb_libpgquery::PGAExpr>(node));
	case sparcdb_libpgquery::T_PGNullTest:
		return TransformNullTest(PGCast<sparcdb_libpgquery::PGNullTest>(node));
	case sparcdb_libpgquery::T_PGResTarget:
		return TransformResTarget(PGCast<sparcdb_libpgquery::PGResTarget>(node));
	case sparcdb_libpgquery::T_PGParamRef:
		return TransformParamRef(PGCast<sparcdb_libpgquery::PGParamRef>(node));
	case sparcdb_libpgquery::T_PGNamedArgExpr:
		return TransformNamedArg(PGCast<sparcdb_libpgquery::PGNamedArgExpr>(node));
	case sparcdb_libpgquery::T_PGSQLValueFunction:
		return TransformSQLValueFunction(PGCast<sparcdb_libpgquery::PGSQLValueFunction>(node));
	case sparcdb_libpgquery::T_PGSetToDefault:
		return make_uniq<DefaultExpression>();
	case sparcdb_libpgquery::T_PGCollateClause:
		return TransformCollateExpr(PGCast<sparcdb_libpgquery::PGCollateClause>(node));
	case sparcdb_libpgquery::T_PGIntervalConstant:
		return TransformInterval(PGCast<sparcdb_libpgquery::PGIntervalConstant>(node));
	case sparcdb_libpgquery::T_PGLambdaFunction:
		return TransformLambda(PGCast<sparcdb_libpgquery::PGLambdaFunction>(node));
	case sparcdb_libpgquery::T_PGSingleArrowFunction:
		return TransformSingleArrow(PGCast<sparcdb_libpgquery::PGSingleArrowFunction>(node));
	case sparcdb_libpgquery::T_PGAIndirection:
		return TransformArrayAccess(PGCast<sparcdb_libpgquery::PGAIndirection>(node));
	case sparcdb_libpgquery::T_PGPositionalReference:
		return TransformPositionalReference(PGCast<sparcdb_libpgquery::PGPositionalReference>(node));
	case sparcdb_libpgquery::T_PGGroupingFunc:
		return TransformGroupingFunction(PGCast<sparcdb_libpgquery::PGGroupingFunc>(node));
	case sparcdb_libpgquery::T_PGAStar:
		return TransformStarExpression(PGCast<sparcdb_libpgquery::PGAStar>(node));
	case sparcdb_libpgquery::T_PGBooleanTest:
		return TransformBooleanTest(PGCast<sparcdb_libpgquery::PGBooleanTest>(node));
	case sparcdb_libpgquery::T_PGMultiAssignRef:
		return TransformMultiAssignRef(PGCast<sparcdb_libpgquery::PGMultiAssignRef>(node));

	default:
		throw NotImplementedException("Expression type %s (%d)", NodetypeToString(node.type), (int)node.type);
	}
}

unique_ptr<ParsedExpression> Transformer::TransformExpression(optional_ptr<sparcdb_libpgquery::PGNode> node) {
	if (!node) {
		return nullptr;
	}
	return TransformExpression(*node);
}

void Transformer::TransformExpressionList(sparcdb_libpgquery::PGList &list,
                                          vector<unique_ptr<ParsedExpression>> &result) {
	for (auto node = list.head; node != nullptr; node = node->next) {
		auto target = PGPointerCast<sparcdb_libpgquery::PGNode>(node->data.ptr_value);

		auto expr = TransformExpression(*target);
		result.push_back(std::move(expr));
	}
}

} // namespace sparcdb
