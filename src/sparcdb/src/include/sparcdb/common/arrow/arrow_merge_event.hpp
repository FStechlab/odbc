//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/arrow/arrow_merge_event.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parallel/base_pipeline_event.hpp"
#include "sparcdb/parallel/task.hpp"
#include "sparcdb/common/types/batched_data_collection.hpp"
#include "sparcdb/parallel/pipeline.hpp"
#include "sparcdb/common/vector.hpp"
#include "sparcdb/common/shared_ptr.hpp"
#include "sparcdb/common/arrow/arrow_converter.hpp"
#include "sparcdb/storage/buffer_manager.hpp"
#include "sparcdb/main/chunk_scan_state/batched_data_collection.hpp"
#include "sparcdb/execution/executor.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/common/unique_ptr.hpp"
#include "sparcdb/common/helper.hpp"
#include "sparcdb/common/arrow/arrow_query_result.hpp"

namespace sparcdb {

// Task to create one RecordBatch by (partially) scanning a BatchedDataCollection
class ArrowBatchTask : public ExecutorTask {
public:
	ArrowBatchTask(ArrowQueryResult &result, vector<idx_t> record_batch_indices, Executor &executor,
	               shared_ptr<Event> event_p, BatchCollectionChunkScanState scan_state, vector<string> names,
	               idx_t batch_size);
	void ProduceRecordBatches();
	TaskExecutionResult ExecuteTask(TaskExecutionMode mode) override;

	string TaskType() const override {
		return "ArrowBatchTask";
	}

private:
	ArrowQueryResult &result;
	vector<idx_t> record_batch_indices;
	shared_ptr<Event> event;
	idx_t batch_size;
	vector<string> names;
	BatchCollectionChunkScanState scan_state;
};

class ArrowMergeEvent : public BasePipelineEvent {
public:
	ArrowMergeEvent(ArrowQueryResult &result, BatchedDataCollection &batches, Pipeline &pipeline_p);

public:
	void Schedule() override;

public:
	ArrowQueryResult &result;
	BatchedDataCollection &batches;

private:
	//! The max size of a record batch to output
	idx_t record_batch_size;
};

} // namespace sparcdb
