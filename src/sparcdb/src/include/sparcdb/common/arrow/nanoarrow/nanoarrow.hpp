#pragma once

#include "sparcdb/common/arrow/nanoarrow/nanoarrow.h"

// Bring in the symbols from sparcdb_nanoarrow into sparcdb
namespace sparcdb {

// using sparcdb_nanoarrow::ArrowBuffer; //We have a variant of this that should be renamed
using sparcdb_nanoarrow::ArrowBufferAllocator;
using sparcdb_nanoarrow::ArrowError;
using sparcdb_nanoarrow::ArrowSchemaView;
using sparcdb_nanoarrow::ArrowStringView;

} // namespace sparcdb
