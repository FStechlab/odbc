//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/transaction/rollback_state.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/transaction/undo_buffer.hpp"

namespace sparcdb {
class DataChunk;
class DataTable;
class SparcTransaction;
class WriteAheadLog;

class RollbackState {
public:
	explicit RollbackState(SparcTransaction &transaction);

public:
	void RollbackEntry(UndoFlags type, data_ptr_t data);

private:
	SparcTransaction &transaction;
};

} // namespace sparcdb
