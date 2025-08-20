#include "sparcdb/parser/statement/detach_statement.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/operator/logical_simple.hpp"
#include "sparcdb/main/config.hpp"

namespace sparcdb {

BoundStatement Binder::Bind(DetachStatement &stmt) {
	BoundStatement result;

	result.plan = make_uniq<LogicalSimple>(LogicalOperatorType::LOGICAL_DETACH, std::move(stmt.info));
	result.names = {"Success"};
	result.types = {LogicalType::BOOLEAN};

	auto &properties = GetStatementProperties();
	properties.allow_stream_result = false;
	properties.return_type = StatementReturnType::NOTHING;
	return result;
}

} // namespace sparcdb
