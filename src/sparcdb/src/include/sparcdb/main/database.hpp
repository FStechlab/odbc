//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/database.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/winapi.hpp"
#include "sparcdb/main/capi/extension_api.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/main/extension.hpp"
#include "sparcdb/main/extension_install_info.hpp"
#include "sparcdb/main/settings.hpp"
#include "sparcdb/main/valid_checker.hpp"

namespace sparcdb {
class BufferManager;
class DatabaseManager;
class StorageManager;
class Catalog;
class TransactionManager;
class ConnectionManager;
class FileSystem;
class TaskScheduler;
class ObjectCache;
struct AttachInfo;
struct AttachOptions;
class DatabaseFileSystem;
struct DatabaseCacheEntry;
class LogManager;
class ExternalFileCache;

struct ExtensionInfo {
	bool is_loaded;
	unique_ptr<ExtensionInstallInfo> install_info;
	unique_ptr<ExtensionLoadedInfo> load_info;
};

class DatabaseInstance : public enable_shared_from_this<DatabaseInstance> {
	friend class SparcDB;

public:
	SPARCDB_API DatabaseInstance();
	SPARCDB_API ~DatabaseInstance();

	DBConfig config;

public:
	BufferPool &GetBufferPool() const;
	SPARCDB_API SecretManager &GetSecretManager();
	SPARCDB_API BufferManager &GetBufferManager();
	SPARCDB_API const BufferManager &GetBufferManager() const;
	SPARCDB_API DatabaseManager &GetDatabaseManager();
	SPARCDB_API FileSystem &GetFileSystem();
	SPARCDB_API ExternalFileCache &GetExternalFileCache();
	SPARCDB_API TaskScheduler &GetScheduler();
	SPARCDB_API ObjectCache &GetObjectCache();
	SPARCDB_API ConnectionManager &GetConnectionManager();
	SPARCDB_API ValidChecker &GetValidChecker();
	SPARCDB_API LogManager &GetLogManager() const;
	SPARCDB_API void SetExtensionLoaded(const string &extension_name, ExtensionInstallInfo &install_info);

	SPARCDB_API const sparcdb_ext_api_v1 GetExtensionAPIV1();

	idx_t NumberOfThreads();

	SPARCDB_API static DatabaseInstance &GetDatabase(ClientContext &context);
	SPARCDB_API static const DatabaseInstance &GetDatabase(const ClientContext &context);

	SPARCDB_API const unordered_map<string, ExtensionInfo> &GetExtensions();
	SPARCDB_API bool ExtensionIsLoaded(const string &name);

	SPARCDB_API SettingLookupResult TryGetCurrentSetting(const string &key, Value &result) const;

	unique_ptr<AttachedDatabase> CreateAttachedDatabase(ClientContext &context, AttachInfo &info,
	                                                    AttachOptions &options);

	void AddExtensionInfo(const string &name, const ExtensionLoadedInfo &info);

private:
	void Initialize(const char *path, DBConfig *config);
	void LoadExtensionSettings();
	void CreateMainDatabase();

	void Configure(DBConfig &config, const char *path);

private:
	shared_ptr<BufferManager> buffer_manager;
	unique_ptr<DatabaseManager> db_manager;
	unique_ptr<TaskScheduler> scheduler;
	unique_ptr<ObjectCache> object_cache;
	unique_ptr<ConnectionManager> connection_manager;
	unordered_map<string, ExtensionInfo> loaded_extensions_info;
	ValidChecker db_validity;
	unique_ptr<DatabaseFileSystem> db_file_system;
	shared_ptr<LogManager> log_manager;
	unique_ptr<ExternalFileCache> external_file_cache;

	sparcdb_ext_api_v1 (*create_api_v1)();
};

//! The database object. This object holds the catalog and all the
//! database-specific meta information.
class SparcDB {
public:
	SPARCDB_API explicit SparcDB(const char *path = nullptr, DBConfig *config = nullptr);
	SPARCDB_API explicit SparcDB(const string &path, DBConfig *config = nullptr);
	SPARCDB_API explicit SparcDB(DatabaseInstance &instance);

	SPARCDB_API ~SparcDB();

	//! Reference to the actual database instance
	shared_ptr<DatabaseInstance> instance;

public:
	// Load a statically loaded extension by its class
	template <class T>
	void LoadStaticExtension() {
		T extension;
		if (ExtensionIsLoaded(extension.Name())) {
			return;
		}
		extension.Load(*this);
		ExtensionInstallInfo install_info;
		install_info.mode = ExtensionInstallMode::STATICALLY_LINKED;
		install_info.version = extension.Version();
		instance->SetExtensionLoaded(extension.Name(), install_info);
	}

	// DEPRECATED function that some extensions may still use to call their own Load method from the
	// _init function of their loadable extension. Don't use this. Instead opt for a static LoadInternal function called
	// from both the _init function and the Extension::Load. (see autocomplete extension)
	// TODO: when to remove this function?
	template <class T>
	void LoadExtension() {
		T extension;
		extension.Load(*this);
	}

	SPARCDB_API FileSystem &GetFileSystem();

	SPARCDB_API idx_t NumberOfThreads();
	SPARCDB_API static const char *SourceID();
	SPARCDB_API static const char *LibraryVersion();
	SPARCDB_API static const char *ReleaseCodename();
	SPARCDB_API static idx_t StandardVectorSize();
	SPARCDB_API static string Platform();
	SPARCDB_API bool ExtensionIsLoaded(const string &name);
};

} // namespace sparcdb
