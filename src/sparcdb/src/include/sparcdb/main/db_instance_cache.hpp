//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/db_instance_cache.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/main/connection_manager.hpp"
#include "sparcdb/main/database.hpp"
#include "sparcdb/common/unordered_map.hpp"
#include "sparcdb/function/replacement_scan.hpp"
#include <functional>

namespace sparcdb {
class DBInstanceCache;

struct DatabaseCacheEntry {
	DatabaseCacheEntry();
	explicit DatabaseCacheEntry(const shared_ptr<SparcDB> &database);
	~DatabaseCacheEntry();

	weak_ptr<SparcDB> database;
};

class DBInstanceCache {
public:
	DBInstanceCache() {
	}

	//! Gets a DB Instance from the cache if already exists (Fails if the configurations do not match)
	shared_ptr<SparcDB> GetInstance(const string &database, const DBConfig &config_dict);

	//! Creates and caches a new DB Instance (Fails if a cached instance already exists)
	shared_ptr<SparcDB> CreateInstance(const string &database, DBConfig &config_dict, bool cache_instance = true,
	                                  const std::function<void(SparcDB &)> &on_create = nullptr);

	//! Either returns an existing entry, or creates and caches a new DB Instance
	shared_ptr<SparcDB> GetOrCreateInstance(const string &database, DBConfig &config_dict, bool cache_instance,
	                                       const std::function<void(SparcDB &)> &on_create = nullptr);

private:
	//! A map with the cached instances <absolute_path/instance>
	unordered_map<string, weak_ptr<DatabaseCacheEntry>> db_instances;

	//! Lock to alter cache
	mutex cache_lock;

private:
	shared_ptr<SparcDB> GetInstanceInternal(const string &database, const DBConfig &config_dict);
	shared_ptr<SparcDB> CreateInstanceInternal(const string &database, DBConfig &config_dict, bool cache_instance,
	                                          const std::function<void(SparcDB &)> &on_create);
};
} // namespace sparcdb
