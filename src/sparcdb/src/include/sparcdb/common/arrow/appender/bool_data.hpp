//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/arrow/appender/bool_data.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/arrow/appender/append_data.hpp"
#include "sparcdb/common/types/vector.hpp"

namespace sparcdb {

struct ArrowBoolData {
public:
	static void Initialize(ArrowAppendData &result, const LogicalType &type, idx_t capacity);
	static void Append(ArrowAppendData &append_data, Vector &input, idx_t from, idx_t to, idx_t input_size);
	static void Finalize(ArrowAppendData &append_data, const LogicalType &type, ArrowArray *result);
};

} // namespace sparcdb
