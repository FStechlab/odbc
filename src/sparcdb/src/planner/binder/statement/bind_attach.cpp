#include "sparcdb/planner/binder.hpp"
#include "sparcdb/parser/statement/attach_statement.hpp"
#include "sparcdb/parser/tableref/table_function_ref.hpp"
#include "sparcdb/planner/tableref/bound_table_function.hpp"
#include "sparcdb/planner/operator/logical_simple.hpp"

namespace sparcdb {

BoundStatement Binder::Bind(AttachStatement &stmt) {
	BoundStatement result;
	result.types = {LogicalType::BOOLEAN};
	result.names = {"Success"};

	result.plan = make_uniq<LogicalSimple>(LogicalOperatorType::LOGICAL_ATTACH, std::move(stmt.info));

	auto &properties = GetStatementProperties();
	properties.allow_stream_result = false;
	properties.return_type = StatementReturnType::NOTHING;
	return result;
}

} // namespace sparcdb
