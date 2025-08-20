//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/compression/patas/patas_compress.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/bitpacking.hpp"
#include "sparcdb/storage/compression/patas/patas.hpp"
#include "sparcdb/function/compression_function.hpp"
#include "sparcdb/storage/compression/patas/patas_analyze.hpp"

#include "sparcdb/common/limits.hpp"
#include "sparcdb/common/types/null_value.hpp"
#include "sparcdb/function/compression/compression.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/storage/buffer_manager.hpp"

#include "sparcdb/storage/table/column_data_checkpointer.hpp"
#include "sparcdb/storage/table/column_segment.hpp"
#include "sparcdb/common/operator/subtract.hpp"

#include <functional>

namespace sparcdb {

// State

template <class T>
struct PatasCompressionState : public CompressionState {};

// Compression Functions

template <class T>
unique_ptr<CompressionState> PatasInitCompression(ColumnDataCheckpointData &checkpoint_data,
                                                  unique_ptr<AnalyzeState> state) {
	throw InternalException("Patas has been deprecated, can no longer be used to compress data");
	return nullptr;
}

template <class T>
void PatasCompress(CompressionState &state_p, Vector &scan_vector, idx_t count) {
	throw InternalException("Patas has been deprecated, can no longer be used to compress data");
}

template <class T>
void PatasFinalizeCompress(CompressionState &state_p) {
	throw InternalException("Patas has been deprecated, can no longer be used to compress data");
}

} // namespace sparcdb
