#include "sparcdb/execution/operator/helper/physical_prepare.hpp"
#include "sparcdb/main/client_data.hpp"

namespace sparcdb {

SourceResultType PhysicalPrepare::GetData(ExecutionContext &context, DataChunk &chunk,
                                          OperatorSourceInput &input) const {
	auto &client = context.client;

	// store the prepared statement in the context
	ClientData::Get(client).prepared_statements[name] = prepared;

	return SourceResultType::FINISHED;
}

} // namespace sparcdb
