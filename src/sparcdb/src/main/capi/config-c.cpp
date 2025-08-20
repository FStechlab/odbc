#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/common/types/value.hpp"
#include "sparcdb/main/extension_helper.hpp"

using sparcdb::DBConfig;
using sparcdb::Value;

// config
sparcdb_state sparcdb_create_config(sparcdb_config *out_config) {
	if (!out_config) {
		return SparcDBError;
	}
	try {
		*out_config = nullptr;
		auto config = new DBConfig();
		*out_config = reinterpret_cast<sparcdb_config>(config);
		config->SetOptionByName("sparcdb_api", "capi");
	} catch (...) { // LCOV_EXCL_START
		return SparcDBError;
	} // LCOV_EXCL_STOP
	return SparcDBSuccess;
}

size_t sparcdb_config_count() {
	return DBConfig::GetOptionCount() + sparcdb::ExtensionHelper::ArraySize(sparcdb::EXTENSION_SETTINGS);
}

sparcdb_state sparcdb_get_config_flag(size_t index, const char **out_name, const char **out_description) {
	auto option = DBConfig::GetOptionByIndex(index);
	if (option) {
		if (out_name) {
			*out_name = option->name;
		}
		if (out_description) {
			*out_description = option->description;
		}
		return SparcDBSuccess;
	}

	// extension index?
	auto entry = sparcdb::ExtensionHelper::GetArrayEntry(sparcdb::EXTENSION_SETTINGS, index - DBConfig::GetOptionCount());
	if (!entry) {
		return SparcDBError;
	}
	if (out_name) {
		*out_name = entry->name;
	}
	if (out_description) {
		*out_description = entry->extension;
	}
	return SparcDBSuccess;
}

sparcdb_state sparcdb_set_config(sparcdb_config config, const char *name, const char *option) {
	if (!config || !name || !option) {
		return SparcDBError;
	}

	try {
		auto db_config = (DBConfig *)config;
		db_config->SetOptionByName(name, Value(option));
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}

void sparcdb_destroy_config(sparcdb_config *config) {
	if (!config) {
		return;
	}
	if (*config) {
		auto db_config = (DBConfig *)*config;
		delete db_config;
		*config = nullptr;
	}
}
