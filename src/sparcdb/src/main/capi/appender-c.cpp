#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/uhugeint.hpp"

using sparcdb::Appender;
using sparcdb::AppenderWrapper;
using sparcdb::Connection;
using sparcdb::date_t;
using sparcdb::dtime_t;
using sparcdb::ErrorData;
using sparcdb::hugeint_t;
using sparcdb::interval_t;
using sparcdb::string_t;
using sparcdb::timestamp_t;
using sparcdb::uhugeint_t;

sparcdb_state sparcdb_appender_create(sparcdb_connection connection, const char *schema, const char *table,
                                    sparcdb_appender *out_appender) {
	return sparcdb_appender_create_ext(connection, INVALID_CATALOG, schema, table, out_appender);
}

sparcdb_state sparcdb_appender_create_ext(sparcdb_connection connection, const char *catalog, const char *schema,
                                        const char *table, sparcdb_appender *out_appender) {
	Connection *conn = reinterpret_cast<Connection *>(connection);

	if (!connection || !table || !out_appender) {
		return SparcDBError;
	}
	if (catalog == nullptr) {
		catalog = INVALID_CATALOG;
	}
	if (schema == nullptr) {
		schema = DEFAULT_SCHEMA;
	}

	auto wrapper = new AppenderWrapper();
	*out_appender = (sparcdb_appender)wrapper;
	try {
		wrapper->appender = sparcdb::make_uniq<Appender>(*conn, catalog, schema, table);
	} catch (std::exception &ex) {
		ErrorData error(ex);
		wrapper->error = error.RawMessage();
		return SparcDBError;
	} catch (...) { // LCOV_EXCL_START
		wrapper->error = "Unknown create appender error";
		return SparcDBError;
	} // LCOV_EXCL_STOP
	return SparcDBSuccess;
}

sparcdb_state sparcdb_appender_destroy(sparcdb_appender *appender) {
	if (!appender || !*appender) {
		return SparcDBError;
	}
	auto state = sparcdb_appender_close(*appender);
	auto wrapper = reinterpret_cast<AppenderWrapper *>(*appender);
	if (wrapper) {
		delete wrapper;
	}
	*appender = nullptr;
	return state;
}

template <class FUN>
sparcdb_state sparcdb_appender_run_function(sparcdb_appender appender, FUN &&function) {
	if (!appender) {
		return SparcDBError;
	}
	auto wrapper = reinterpret_cast<AppenderWrapper *>(appender);
	if (!wrapper->appender) {
		return SparcDBError;
	}
	try {
		function(*wrapper->appender);
	} catch (std::exception &ex) {
		ErrorData error(ex);
		wrapper->error = error.RawMessage();
		return SparcDBError;
	} catch (...) { // LCOV_EXCL_START
		wrapper->error = "Unknown appender error.";
		return SparcDBError;
	} // LCOV_EXCL_STOP
	return SparcDBSuccess;
}

sparcdb_state sparcdb_appender_add_column(sparcdb_appender appender, const char *name) {
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.AddColumn(name); });
}

sparcdb_state sparcdb_appender_clear_columns(sparcdb_appender appender) {
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.ClearColumns(); });
}

const char *sparcdb_appender_error(sparcdb_appender appender) {
	if (!appender) {
		return nullptr;
	}
	auto wrapper = reinterpret_cast<AppenderWrapper *>(appender);
	if (wrapper->error.empty()) {
		return nullptr;
	}
	return wrapper->error.c_str();
}

sparcdb_state sparcdb_appender_begin_row(sparcdb_appender appender) {
	return SparcDBSuccess;
}

sparcdb_state sparcdb_appender_end_row(sparcdb_appender appender) {
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.EndRow(); });
}

template <class T>
sparcdb_state sparcdb_append_internal(sparcdb_appender appender, T value) {
	if (!appender) {
		return SparcDBError;
	}
	auto *appender_instance = reinterpret_cast<AppenderWrapper *>(appender);
	try {
		appender_instance->appender->Append<T>(value);
	} catch (std::exception &ex) {
		ErrorData error(ex);
		appender_instance->error = error.RawMessage();
		return SparcDBError;
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}

sparcdb_state sparcdb_append_default(sparcdb_appender appender) {
	if (!appender) {
		return SparcDBError;
	}
	auto *appender_instance = reinterpret_cast<AppenderWrapper *>(appender);

	try {
		appender_instance->appender->AppendDefault();
	} catch (std::exception &ex) {
		ErrorData error(ex);
		appender_instance->error = error.RawMessage();
		return SparcDBError;
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}

sparcdb_state sparcdb_append_default_to_chunk(sparcdb_appender appender, sparcdb_data_chunk chunk, idx_t col, idx_t row) {
	if (!appender || !chunk) {
		return SparcDBError;
	}

	auto *appender_instance = reinterpret_cast<AppenderWrapper *>(appender);

	auto data_chunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);

	try {
		appender_instance->appender->AppendDefault(*data_chunk, col, row);
	} catch (std::exception &ex) {
		ErrorData error(ex);
		appender_instance->error = error.RawMessage();
		return SparcDBError;
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}

sparcdb_state sparcdb_append_bool(sparcdb_appender appender, bool value) {
	return sparcdb_append_internal<bool>(appender, value);
}

sparcdb_state sparcdb_append_int8(sparcdb_appender appender, int8_t value) {
	return sparcdb_append_internal<int8_t>(appender, value);
}

sparcdb_state sparcdb_append_int16(sparcdb_appender appender, int16_t value) {
	return sparcdb_append_internal<int16_t>(appender, value);
}

sparcdb_state sparcdb_append_int32(sparcdb_appender appender, int32_t value) {
	return sparcdb_append_internal<int32_t>(appender, value);
}

sparcdb_state sparcdb_append_int64(sparcdb_appender appender, int64_t value) {
	return sparcdb_append_internal<int64_t>(appender, value);
}

sparcdb_state sparcdb_append_hugeint(sparcdb_appender appender, sparcdb_hugeint value) {
	hugeint_t internal;
	internal.lower = value.lower;
	internal.upper = value.upper;
	return sparcdb_append_internal<hugeint_t>(appender, internal);
}

sparcdb_state sparcdb_append_uint8(sparcdb_appender appender, uint8_t value) {
	return sparcdb_append_internal<uint8_t>(appender, value);
}

sparcdb_state sparcdb_append_uint16(sparcdb_appender appender, uint16_t value) {
	return sparcdb_append_internal<uint16_t>(appender, value);
}

sparcdb_state sparcdb_append_uint32(sparcdb_appender appender, uint32_t value) {
	return sparcdb_append_internal<uint32_t>(appender, value);
}

sparcdb_state sparcdb_append_uint64(sparcdb_appender appender, uint64_t value) {
	return sparcdb_append_internal<uint64_t>(appender, value);
}

sparcdb_state sparcdb_append_uhugeint(sparcdb_appender appender, sparcdb_uhugeint value) {
	uhugeint_t internal;
	internal.lower = value.lower;
	internal.upper = value.upper;
	return sparcdb_append_internal<uhugeint_t>(appender, internal);
}

sparcdb_state sparcdb_append_float(sparcdb_appender appender, float value) {
	return sparcdb_append_internal<float>(appender, value);
}

sparcdb_state sparcdb_append_double(sparcdb_appender appender, double value) {
	return sparcdb_append_internal<double>(appender, value);
}

sparcdb_state sparcdb_append_date(sparcdb_appender appender, sparcdb_date value) {
	return sparcdb_append_internal<date_t>(appender, date_t(value.days));
}

sparcdb_state sparcdb_append_time(sparcdb_appender appender, sparcdb_time value) {
	return sparcdb_append_internal<dtime_t>(appender, dtime_t(value.micros));
}

sparcdb_state sparcdb_append_timestamp(sparcdb_appender appender, sparcdb_timestamp value) {
	return sparcdb_append_internal<timestamp_t>(appender, timestamp_t(value.micros));
}

sparcdb_state sparcdb_append_interval(sparcdb_appender appender, sparcdb_interval value) {
	interval_t interval;
	interval.months = value.months;
	interval.days = value.days;
	interval.micros = value.micros;
	return sparcdb_append_internal<interval_t>(appender, interval);
}

sparcdb_state sparcdb_append_null(sparcdb_appender appender) {
	return sparcdb_append_internal<std::nullptr_t>(appender, nullptr);
}

sparcdb_state sparcdb_append_varchar(sparcdb_appender appender, const char *val) {
	return sparcdb_append_internal<const char *>(appender, val);
}

sparcdb_state sparcdb_append_varchar_length(sparcdb_appender appender, const char *val, idx_t length) {
	return sparcdb_append_internal<string_t>(appender, string_t(val, sparcdb::UnsafeNumericCast<uint32_t>(length)));
}

sparcdb_state sparcdb_append_blob(sparcdb_appender appender, const void *data, idx_t length) {
	auto value = sparcdb::Value::BLOB((sparcdb::const_data_ptr_t)data, length);
	return sparcdb_append_internal<sparcdb::Value>(appender, value);
}

sparcdb_state sparcdb_appender_flush(sparcdb_appender appender) {
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.Flush(); });
}

sparcdb_state sparcdb_appender_close(sparcdb_appender appender) {
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.Close(); });
}

idx_t sparcdb_appender_column_count(sparcdb_appender appender) {
	if (!appender) {
		return 0;
	}

	auto wrapper = reinterpret_cast<AppenderWrapper *>(appender);
	if (!wrapper->appender) {
		return 0;
	}

	return wrapper->appender->GetActiveTypes().size();
}

sparcdb_logical_type sparcdb_appender_column_type(sparcdb_appender appender, idx_t col_idx) {
	if (!appender || col_idx >= sparcdb_appender_column_count(appender)) {
		return nullptr;
	}

	auto wrapper = reinterpret_cast<AppenderWrapper *>(appender);
	if (!wrapper->appender) {
		return nullptr;
	}

	auto &logical_type = wrapper->appender->GetActiveTypes()[col_idx];
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(logical_type));
}

sparcdb_state sparcdb_append_value(sparcdb_appender appender, sparcdb_value value) {
	return sparcdb_append_internal<sparcdb::Value>(appender, *(reinterpret_cast<sparcdb::Value *>(value)));
}

sparcdb_state sparcdb_append_data_chunk(sparcdb_appender appender, sparcdb_data_chunk chunk) {
	if (!chunk) {
		return SparcDBError;
	}
	auto data_chunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	return sparcdb_appender_run_function(appender, [&](Appender &appender) { appender.AppendDataChunk(*data_chunk); });
}
