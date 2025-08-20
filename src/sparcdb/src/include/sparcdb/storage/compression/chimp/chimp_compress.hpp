//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/compression/chimp/chimp_compress.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/storage/compression/chimp/chimp.hpp"
#include "sparcdb/function/compression_function.hpp"
#include "sparcdb/storage/compression/chimp/chimp_analyze.hpp"

#include "sparcdb/common/helper.hpp"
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

template <class T>
struct ChimpCompressionState : public CompressionState {};

// Compression Functions

template <class T>
unique_ptr<CompressionState> ChimpInitCompression(ColumnDataCheckpointData &checkpoint_data,
                                                  unique_ptr<AnalyzeState> state) {
	throw InternalException("Chimp has been deprecated, can no longer be used to compress data");
	return nullptr;
}

template <class T>
void ChimpCompress(CompressionState &state_p, Vector &scan_vector, idx_t count) {
	throw InternalException("Chimp has been deprecated, can no longer be used to compress data");
}

template <class T>
void ChimpFinalizeCompress(CompressionState &state_p) {
	throw InternalException("Chimp has been deprecated, can no longer be used to compress data");
}

} // namespace sparcdb
