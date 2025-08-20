#include "sparcdb/execution/operator/scan/physical_empty_result.hpp"

namespace sparcdb {

SourceResultType PhysicalEmptyResult::GetData(ExecutionContext &context, DataChunk &chunk,
                                              OperatorSourceInput &input) const {
	return SourceResultType::FINISHED;
}

} // namespace sparcdb
