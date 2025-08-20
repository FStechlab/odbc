//===----------------------------------------------------------------------===//
//                         SparcDB
//
// common/adbc/single_batch_array_stream.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/arrow/arrow.hpp"
#include "sparcdb/common/adbc/adbc.h"

namespace sparcdb_adbc {

struct SingleBatchArrayStream {
	struct ArrowSchema schema;
	struct ArrowArray batch;
};

AdbcStatusCode BatchToArrayStream(struct ArrowArray *values, struct ArrowSchema *schema,
                                  struct ArrowArrayStream *stream, struct AdbcError *error);

} // namespace sparcdb_adbc
