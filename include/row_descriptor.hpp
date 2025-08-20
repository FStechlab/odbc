#ifndef ROW_DESCRIPTOR_HPP
#define ROW_DESCRIPTOR_HPP

#include "sparcdb_odbc.hpp"

namespace sparcdb {
class RowDescriptor {
public:
	explicit RowDescriptor(OdbcHandleStmt *stmt_ptr);
	~RowDescriptor() {
	}
	OdbcHandleDesc *GetIRD();
	OdbcHandleDesc *GetARD();
	void Clear();
	void SetCurrentARD(OdbcHandleDesc *new_ard);
	void Reset();
	void ResetCurrentARD();

public:
	// implicitly allocated descriptors
	sparcdb::unique_ptr<OdbcHandleDesc> ard;
	sparcdb::unique_ptr<OdbcHandleDesc> ird;

private:
	OdbcHandleStmt *stmt;
	// pointer to the current ARD descriptor
	OdbcHandleDesc *cur_ard;
};
} // namespace sparcdb

#endif
