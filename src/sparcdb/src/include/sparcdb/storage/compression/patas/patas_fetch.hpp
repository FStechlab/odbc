//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/compression/patas/patas_fetch.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/storage/compression/patas/patas.hpp"
#include "sparcdb/storage/compression/patas/patas_scan.hpp"

#include "sparcdb/common/limits.hpp"
#include "sparcdb/common/types/null_value.hpp"
#include "sparcdb/function/compression/compression.hpp"
#include "sparcdb/function/compression_function.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/storage/buffer_manager.hpp"

#include "sparcdb/storage/table/column_data_checkpointer.hpp"
#include "sparcdb/storage/table/column_segment.hpp"
#include "sparcdb/common/operator/subtract.hpp"

namespace sparcdb {

template <class T>
void PatasFetchRow(ColumnSegment &segment, ColumnFetchState &state, row_t row_id, Vector &result, idx_t result_idx) {
	using EXACT_TYPE = typename FloatingToExact<T>::TYPE;

	PatasScanState<T> scan_state(segment);
	scan_state.Skip(segment, UnsafeNumericCast<idx_t>(row_id));
	auto result_data = FlatVector::GetData<EXACT_TYPE>(result);
	result_data[result_idx] = (EXACT_TYPE)0;

	if (scan_state.GroupFinished() && scan_state.total_value_count < scan_state.count) {
		scan_state.LoadGroup(scan_state.group_state.values);
	}
	scan_state.group_state.Scan((uint8_t *)(result_data + result_idx), 1);
	scan_state.total_value_count++;
}

} // namespace sparcdb
