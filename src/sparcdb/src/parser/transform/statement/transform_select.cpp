#include "sparcdb/parser/statement/select_statement.hpp"
#include "sparcdb/parser/transformer.hpp"
#include "sparcdb/common/string_util.hpp"

namespace sparcdb {

unique_ptr<QueryNode> Transformer::TransformSelectNode(sparcdb_libpgquery::PGNode &node, bool is_select) {
	switch (node.type) {
	case sparcdb_libpgquery::T_PGVariableShowSelectStmt:
		return TransformShowSelect(PGCast<sparcdb_libpgquery::PGVariableShowSelectStmt>(node));
	case sparcdb_libpgquery::T_PGVariableShowStmt:
		return TransformShow(PGCast<sparcdb_libpgquery::PGVariableShowStmt>(node));
	default:
		return TransformSelectNodeInternal(PGCast<sparcdb_libpgquery::PGSelectStmt>(node), is_select);
	}
}

unique_ptr<QueryNode> Transformer::TransformSelectNodeInternal(sparcdb_libpgquery::PGSelectStmt &select,
                                                               bool is_select) {
	// Both Insert/Create Table As uses this.
	if (is_select) {
		if (select.intoClause) {
			throw ParserException("SELECT INTO not supported!");
		}
		if (select.lockingClause) {
			throw ParserException("SELECT locking clause is not supported!");
		}
	}
	unique_ptr<QueryNode> stmt = nullptr;
	if (select.pivot) {
		stmt = TransformPivotStatement(select);
	} else {
		stmt = TransformSelectInternal(select);
	}
	return TransformMaterializedCTE(std::move(stmt));
}

unique_ptr<SelectStatement> Transformer::TransformSelectStmt(sparcdb_libpgquery::PGSelectStmt &select, bool is_select) {
	auto result = make_uniq<SelectStatement>();
	result->node = TransformSelectNodeInternal(select, is_select);
	return result;
}

unique_ptr<SelectStatement> Transformer::TransformSelectStmt(sparcdb_libpgquery::PGNode &node, bool is_select) {
	auto select_node = TransformSelectNode(node, is_select);
	auto select_statement = make_uniq<SelectStatement>();
	select_statement->node = std::move(select_node);
	return select_statement;
}

} // namespace sparcdb
