#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/parser/expression/constant_expression.hpp"
#include "sparcdb/parser/statement/insert_statement.hpp"
#include "sparcdb/parser/query_node/select_node.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/parser/statement/relation_statement.hpp"

namespace sparcdb {

BoundStatement Binder::Bind(RelationStatement &stmt) {
	return stmt.relation->Bind(*this);
}

} // namespace sparcdb
