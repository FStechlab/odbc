#include "sparcdb/main/capi/capi_internal.hpp"

using sparcdb::CClientContextWrapper;
using sparcdb::Connection;
using sparcdb::DatabaseWrapper;
using sparcdb::DBConfig;
using sparcdb::DBInstanceCacheWrapper;
using sparcdb::SparcDB;
using sparcdb::ErrorData;

sparcdb_instance_cache sparcdb_create_instance_cache() {
	auto wrapper = new DBInstanceCacheWrapper();
	wrapper->instance_cache = sparcdb::make_uniq<sparcdb::DBInstanceCache>();
	return reinterpret_cast<sparcdb_instance_cache>(wrapper);
}

void sparcdb_destroy_instance_cache(sparcdb_instance_cache *instance_cache) {
	if (instance_cache && *instance_cache) {
		auto wrapper = reinterpret_cast<DBInstanceCacheWrapper *>(*instance_cache);
		delete wrapper;
		*instance_cache = nullptr;
	}
}

sparcdb_state sparcdb_open_internal(DBInstanceCacheWrapper *cache, const char *path, sparcdb_database *out,
                                  sparcdb_config config, char **out_error) {
	auto wrapper = new DatabaseWrapper();
	try {
		DBConfig default_config;
		default_config.SetOptionByName("sparcdb_api", "capi");

		DBConfig *db_config = &default_config;
		DBConfig *user_config = reinterpret_cast<DBConfig *>(config);
		if (user_config) {
			db_config = user_config;
		}

		if (cache) {
			sparcdb::string path_str;
			if (path) {
				path_str = path;
			}
			wrapper->database = cache->instance_cache->GetOrCreateInstance(path_str, *db_config, true);
		} else {
			wrapper->database = sparcdb::make_shared_ptr<SparcDB>(path, db_config);
		}

	} catch (std::exception &ex) {
		if (out_error) {
			ErrorData parsed_error(ex);
			*out_error = strdup(parsed_error.Message().c_str());
		}
		delete wrapper;
		return SparcDBError;

	} catch (...) { // LCOV_EXCL_START
		if (out_error) {
			*out_error = strdup("Unknown error");
		}
		delete wrapper;
		return SparcDBError;
	} // LCOV_EXCL_STOP

	*out = reinterpret_cast<sparcdb_database>(wrapper);
	return SparcDBSuccess;
}

sparcdb_state sparcdb_get_or_create_from_cache(sparcdb_instance_cache instance_cache, const char *path,
                                             sparcdb_database *out_database, sparcdb_config config, char **out_error) {
	if (!instance_cache) {
		if (out_error) {
			*out_error = strdup("instance cache cannot be nullptr");
		}
		return SparcDBError;
	}
	auto cache = reinterpret_cast<DBInstanceCacheWrapper *>(instance_cache);
	return sparcdb_open_internal(cache, path, out_database, config, out_error);
}

sparcdb_state sparcdb_open_ext(const char *path, sparcdb_database *out, sparcdb_config config, char **error) {
	return sparcdb_open_internal(nullptr, path, out, config, error);
}

sparcdb_state sparcdb_open(const char *path, sparcdb_database *out) {
	return sparcdb_open_ext(path, out, nullptr, nullptr);
}

void sparcdb_close(sparcdb_database *database) {
	if (database && *database) {
		auto wrapper = reinterpret_cast<DatabaseWrapper *>(*database);
		delete wrapper;
		*database = nullptr;
	}
}

sparcdb_state sparcdb_connect(sparcdb_database database, sparcdb_connection *out) {
	if (!database || !out) {
		return SparcDBError;
	}

	auto wrapper = reinterpret_cast<DatabaseWrapper *>(database);
	Connection *connection;
	try {
		connection = new Connection(*wrapper->database);
	} catch (...) { // LCOV_EXCL_START
		return SparcDBError;
	} // LCOV_EXCL_STOP

	*out = reinterpret_cast<sparcdb_connection>(connection);
	return SparcDBSuccess;
}

void sparcdb_interrupt(sparcdb_connection connection) {
	if (!connection) {
		return;
	}
	Connection *conn = reinterpret_cast<Connection *>(connection);
	conn->Interrupt();
}

sparcdb_query_progress_type sparcdb_query_progress(sparcdb_connection connection) {
	sparcdb_query_progress_type query_progress_type;
	query_progress_type.percentage = -1;
	query_progress_type.total_rows_to_process = 0;
	query_progress_type.rows_processed = 0;
	if (!connection) {
		return query_progress_type;
	}
	Connection *conn = reinterpret_cast<Connection *>(connection);
	auto query_progress = conn->context->GetQueryProgress();
	query_progress_type.total_rows_to_process = query_progress.GetTotalRowsToProcess();
	query_progress_type.rows_processed = query_progress.GetRowsProcesseed();
	query_progress_type.percentage = query_progress.GetPercentage();
	return query_progress_type;
}

void sparcdb_disconnect(sparcdb_connection *connection) {
	if (connection && *connection) {
		Connection *conn = reinterpret_cast<Connection *>(*connection);
		delete conn;
		*connection = nullptr;
	}
}

void sparcdb_connection_get_client_context(sparcdb_connection connection, sparcdb_client_context *out_context) {
	if (!connection || !out_context) {
		return;
	}
	Connection *conn = reinterpret_cast<Connection *>(connection);
	auto wrapper = new CClientContextWrapper(*conn->context);
	*out_context = reinterpret_cast<sparcdb_client_context>(wrapper);
}

idx_t sparcdb_client_context_get_connection_id(sparcdb_client_context context) {
	auto wrapper = reinterpret_cast<CClientContextWrapper *>(context);
	return wrapper->context.GetConnectionId();
}

void sparcdb_destroy_client_context(sparcdb_client_context *context) {
	if (context && *context) {
		auto wrapper = reinterpret_cast<CClientContextWrapper *>(*context);
		delete wrapper;
		*context = nullptr;
	}
}

sparcdb_state sparcdb_query(sparcdb_connection connection, const char *query, sparcdb_result *out) {
	Connection *conn = reinterpret_cast<Connection *>(connection);
	auto result = conn->Query(query);
	return SparcDBTranslateResult(std::move(result), out);
}

const char *sparcdb_library_version() {
	return SparcDB::LibraryVersion();
}

sparcdb_value sparcdb_get_table_names(sparcdb_connection connection, const char *query, bool qualified) {
	Connection *conn = reinterpret_cast<Connection *>(connection);
	auto table_names = conn->GetTableNames(query, qualified);

	auto count = table_names.size();
	auto ptr = malloc(count * sizeof(sparcdb_value));
	auto list_values = reinterpret_cast<sparcdb_value *>(ptr);

	idx_t name_ix = 0;
	for (const auto &name : table_names) {
		list_values[name_ix] = sparcdb_create_varchar(name.c_str());
		name_ix++;
	}

	auto varchar_type = sparcdb_create_logical_type(SPARCDB_TYPE_VARCHAR);
	auto list_value = sparcdb_create_list_value(varchar_type, list_values, count);

	for (idx_t i = 0; i < count; i++) {
		sparcdb_destroy_value(&list_values[i]);
	}
	sparcdb_free(ptr);
	sparcdb_destroy_logical_type(&varchar_type);

	return list_value;
}
