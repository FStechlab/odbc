#include "sparcdb/parser/statement/select_statement.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/bound_query_node.hpp"

namespace sparcdb {

BoundStatement Binder::Bind(SelectStatement &stmt) {
	auto &properties = GetStatementProperties();
	properties.allow_stream_result = true;
	properties.return_type = StatementReturnType::QUERY_RESULT;
	return Bind(*stmt.node);
}

} // namespace sparcdb
