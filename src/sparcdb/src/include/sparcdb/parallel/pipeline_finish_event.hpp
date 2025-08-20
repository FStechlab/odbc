//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parallel/pipeline_finish_event.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parallel/base_pipeline_event.hpp"

namespace sparcdb {
class Executor;

class PipelineFinishEvent : public BasePipelineEvent {
public:
	explicit PipelineFinishEvent(shared_ptr<Pipeline> pipeline);

public:
	void Schedule() override;
	void FinishEvent() override;
};

} // namespace sparcdb
