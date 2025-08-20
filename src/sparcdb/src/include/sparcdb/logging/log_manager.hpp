//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/logging/log_storage.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/logging/logger.hpp"
#include "sparcdb/common/types/timestamp.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"

namespace sparcdb {
class LogType;

// Holds global logging state
// - Handles configuration changes
// - Creates Loggers with cached configuration
// - Main sink for logs (either by logging directly into this, or by syncing a pre-cached set of log entries)
// - Holds the log storage
class LogManager : public enable_shared_from_this<LogManager> {
	friend class ThreadSafeLogger;
	friend class ThreadLocalLogger;
	friend class MutableLogger;

public:
	// Note: two step initialization because Logger needs shared pointer to log manager TODO: can we clean up?
	explicit LogManager(DatabaseInstance &db, LogConfig config = LogConfig());
	~LogManager();
	void Initialize();

	SPARCDB_API static LogManager &Get(ClientContext &context);
	unique_ptr<Logger> CreateLogger(LoggingContext context, bool thread_safe = true, bool mutable_settings = false);

	RegisteredLoggingContext RegisterLoggingContext(LoggingContext &context);

	SPARCDB_API bool RegisterLogStorage(const string &name, shared_ptr<LogStorage> &storage);

	//! The global logger can be used whe
	SPARCDB_API Logger &GlobalLogger();
	SPARCDB_API shared_ptr<Logger> GlobalLoggerReference();

	//! Flush everything
	SPARCDB_API void Flush();

	//! Get a shared_ptr to the log storage (For example, to scan it)
	SPARCDB_API shared_ptr<LogStorage> GetLogStorage();
	SPARCDB_API bool CanScan();

	SPARCDB_API void SetEnableLogging(bool enable);
	SPARCDB_API void SetLogMode(LogMode mode);
	SPARCDB_API void SetLogLevel(LogLevel level);
	SPARCDB_API void SetEnabledLogTypes(unordered_set<string> &enabled_log_types);
	SPARCDB_API void SetDisabledLogTypes(unordered_set<string> &disabled_log_types);
	SPARCDB_API void SetLogStorage(DatabaseInstance &db, const string &storage_name);

	SPARCDB_API void SetEnableStructuredLoggers(vector<string> &enabled_logger_types);

	SPARCDB_API void TruncateLogStorage();

	SPARCDB_API LogConfig GetConfig();

	SPARCDB_API void RegisterLogType(unique_ptr<LogType> type);
	SPARCDB_API optional_ptr<const LogType> LookupLogType(const string &type);
	SPARCDB_API void RegisterDefaultLogTypes();

protected:
	RegisteredLoggingContext RegisterLoggingContextInternal(LoggingContext &context);

	// This is to be called by the Loggers only, it does not verify log_level and log_type
	void WriteLogEntry(timestamp_t, const char *log_type, LogLevel log_level, const char *log_message,
	                   const RegisteredLoggingContext &context);
	// This allows efficiently pushing a cached set of log entries into the log manager
	void FlushCachedLogEntries(DataChunk &chunk, const RegisteredLoggingContext &context);

	optional_ptr<const LogType> LookupLogTypeInternal(const string &type);

	mutex lock;
	LogConfig config;

	shared_ptr<Logger> global_logger;

	shared_ptr<LogStorage> log_storage;

	idx_t next_registered_logging_context_index = 0;

	// Any additional LogStorages registered (by extensions for example)
	case_insensitive_map_t<shared_ptr<LogStorage>> registered_log_storages;
	case_insensitive_map_t<unique_ptr<LogType>> registered_log_types;
};

} // namespace sparcdb
