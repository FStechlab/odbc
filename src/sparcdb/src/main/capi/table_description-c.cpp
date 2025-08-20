#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/string_util.hpp"

using sparcdb::Connection;
using sparcdb::ErrorData;
using sparcdb::TableDescription;
using sparcdb::TableDescriptionWrapper;

sparcdb_state sparcdb_table_description_create(sparcdb_connection connection, const char *schema, const char *table,
                                             sparcdb_table_description *out) {
	return sparcdb_table_description_create_ext(connection, INVALID_CATALOG, schema, table, out);
}

sparcdb_state sparcdb_table_description_create_ext(sparcdb_connection connection, const char *catalog, const char *schema,
                                                 const char *table, sparcdb_table_description *out) {
	Connection *conn = reinterpret_cast<Connection *>(connection);

	if (!out) {
		return SparcDBError;
	}
	auto wrapper = new TableDescriptionWrapper();
	*out = reinterpret_cast<sparcdb_table_description>(wrapper);

	if (!connection || !table) {
		return SparcDBError;
	}
	if (catalog == nullptr) {
		catalog = INVALID_CATALOG;
	}
	if (schema == nullptr) {
		schema = DEFAULT_SCHEMA;
	}

	try {
		wrapper->description = conn->TableInfo(catalog, schema, table);
	} catch (std::exception &ex) {
		ErrorData error(ex);
		wrapper->error = error.RawMessage();
		return SparcDBError;
	} catch (...) { // LCOV_EXCL_START
		wrapper->error = "Unknown Connection::TableInfo error";
		return SparcDBError;
	} // LCOV_EXCL_STOP
	if (!wrapper->description) {
		wrapper->error = "No table with that schema+name could be located";
		return SparcDBError;
	}
	return SparcDBSuccess;
}

void sparcdb_table_description_destroy(sparcdb_table_description *table) {
	if (!table || !*table) {
		return;
	}
	auto wrapper = reinterpret_cast<TableDescriptionWrapper *>(*table);
	delete wrapper;
	*table = nullptr;
}

const char *sparcdb_table_description_error(sparcdb_table_description table) {
	if (!table) {
		return nullptr;
	}
	auto wrapper = reinterpret_cast<TableDescriptionWrapper *>(table);
	if (wrapper->error.empty()) {
		return nullptr;
	}
	return wrapper->error.c_str();
}

sparcdb_state GetTableDescription(TableDescriptionWrapper *wrapper, idx_t index) {
	if (!wrapper) {
		return SparcDBError;
	}
	auto &table = wrapper->description;
	if (index >= table->columns.size()) {
		wrapper->error = sparcdb::StringUtil::Format("Column index %d is out of range, table only has %d columns", index,
		                                            table->columns.size());
		return SparcDBError;
	}
	return SparcDBSuccess;
}

sparcdb_state sparcdb_column_has_default(sparcdb_table_description table_description, idx_t index, bool *out) {
	auto wrapper = reinterpret_cast<TableDescriptionWrapper *>(table_description);
	if (GetTableDescription(wrapper, index) == SparcDBError) {
		return SparcDBError;
	}
	if (!out) {
		wrapper->error = "Please provide a valid (non-null) 'out' variable";
		return SparcDBError;
	}

	auto &table = wrapper->description;
	auto &column = table->columns[index];
	*out = column.HasDefaultValue();
	return SparcDBSuccess;
}

char *sparcdb_table_description_get_column_name(sparcdb_table_description table_description, idx_t index) {
	auto wrapper = reinterpret_cast<TableDescriptionWrapper *>(table_description);
	if (GetTableDescription(wrapper, index) == SparcDBError) {
		return nullptr;
	}

	auto &table = wrapper->description;
	auto &column = table->columns[index];

	auto name = column.GetName();
	auto result = reinterpret_cast<char *>(malloc(sizeof(char) * (name.size() + 1)));
	memcpy(result, name.c_str(), name.size());
	result[name.size()] = '\0';

	return result;
}
