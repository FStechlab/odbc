//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/logging/file_system_logger.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

namespace sparcdb {

#define SPARCDB_LOG_FILE_SYSTEM_BYTES(HANDLE, OP, BYTES, POS)                                                           \
	{                                                                                                                  \
		if (HANDLE.logger) {                                                                                           \
			SPARCDB_LOG(HANDLE.logger, FileSystemLogType, HANDLE, OP, BYTES, POS)                                       \
		}                                                                                                              \
	}
#define SPARCDB_LOG_FILE_SYSTEM(HANDLE, OP)                                                                             \
	{                                                                                                                  \
		if (HANDLE.logger) {                                                                                           \
			SPARCDB_LOG(HANDLE.logger, FileSystemLogType, HANDLE, OP)                                                   \
		}                                                                                                              \
	}

// Macros for logging to file handles
#define SPARCDB_LOG_FILE_SYSTEM_READ(HANDLE, BYTES, POS)  SPARCDB_LOG_FILE_SYSTEM_BYTES(HANDLE, "READ", BYTES, POS);
#define SPARCDB_LOG_FILE_SYSTEM_WRITE(HANDLE, BYTES, POS) SPARCDB_LOG_FILE_SYSTEM_BYTES(HANDLE, "WRITE", BYTES, POS);
#define SPARCDB_LOG_FILE_SYSTEM_OPEN(HANDLE)              SPARCDB_LOG_FILE_SYSTEM(HANDLE, "OPEN");
#define SPARCDB_LOG_FILE_SYSTEM_CLOSE(HANDLE)             SPARCDB_LOG_FILE_SYSTEM(HANDLE, "CLOSE");

} // namespace sparcdb
