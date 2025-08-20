//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/profiling_node.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/deque.hpp"
#include "sparcdb/common/enums/profiler_format.hpp"
#include "sparcdb/common/pair.hpp"
#include "sparcdb/common/profiler.hpp"
#include "sparcdb/common/reference_map.hpp"
#include "sparcdb/common/string_util.hpp"
#include "sparcdb/common/types/data_chunk.hpp"
#include "sparcdb/common/unordered_map.hpp"
#include "sparcdb/common/winapi.hpp"
#include "sparcdb/execution/expression_executor_state.hpp"
#include "sparcdb/execution/physical_operator.hpp"
#include "sparcdb/main/profiling_info.hpp"

namespace sparcdb {

//! Recursive tree mirroring the operator tree.
class ProfilingNode {
public:
	explicit ProfilingNode() {
	}
	virtual ~ProfilingNode() {};

private:
	ProfilingInfo profiling_info;

public:
	idx_t depth = 0;
	vector<unique_ptr<ProfilingNode>> children;

public:
	idx_t GetChildCount() {
		return children.size();
	}
	ProfilingInfo &GetProfilingInfo() {
		return profiling_info;
	}
	const ProfilingInfo &GetProfilingInfo() const {
		return profiling_info;
	}
	optional_ptr<ProfilingNode> GetChild(idx_t idx) {
		return children[idx].get();
	}
	optional_ptr<ProfilingNode> AddChild(unique_ptr<ProfilingNode> child) {
		children.push_back(std::move(child));
		return children.back().get();
	}
};

} // namespace sparcdb
