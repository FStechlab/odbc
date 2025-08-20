//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/capi/capi_internal.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb.h"
#include "sparcdb.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/types/data_chunk.hpp"
#include "sparcdb/main/appender.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/planner/expression/bound_parameter_data.hpp"
#include "sparcdb/main/db_instance_cache.hpp"

#include <cstring>
#include <cassert>

#ifdef _WIN32
#ifndef strdup
#define strdup _strdup
#endif
#endif

namespace sparcdb {

struct DBInstanceCacheWrapper {
	unique_ptr<DBInstanceCache> instance_cache;
};

struct DatabaseWrapper {
	shared_ptr<SparcDB> database;
};

struct CClientContextWrapper {
	explicit CClientContextWrapper(ClientContext &context) : context(context) {};
	ClientContext &context;
};

struct PreparedStatementWrapper {
	//! Map of name -> values
	case_insensitive_map_t<BoundParameterData> values;
	unique_ptr<PreparedStatement> statement;
};

struct ExtractStatementsWrapper {
	vector<unique_ptr<SQLStatement>> statements;
	string error;
};

struct PendingStatementWrapper {
	unique_ptr<PendingQueryResult> statement;
	bool allow_streaming;
};

struct ArrowResultWrapper {
	unique_ptr<MaterializedQueryResult> result;
	unique_ptr<DataChunk> current_chunk;
};

struct AppenderWrapper {
	unique_ptr<Appender> appender;
	string error;
};

struct TableDescriptionWrapper {
	unique_ptr<TableDescription> description;
	string error;
};

enum class CAPIResultSetType : uint8_t {
	CAPI_RESULT_TYPE_NONE = 0,
	CAPI_RESULT_TYPE_MATERIALIZED,
	CAPI_RESULT_TYPE_STREAMING,
	CAPI_RESULT_TYPE_DEPRECATED
};

struct SparcDBResultData {
	//! The underlying query result
	unique_ptr<QueryResult> result;
	// Results can only use either the new API or the old API, not a mix of the two
	// They start off as "none" and switch to one or the other when an API method is used
	CAPIResultSetType result_set_type;
};

sparcdb_type ConvertCPPTypeToC(const LogicalType &type);
LogicalTypeId ConvertCTypeToCPP(sparcdb_type c_type);
idx_t GetCTypeSize(sparcdb_type type);
sparcdb_state SparcDBTranslateResult(unique_ptr<QueryResult> result, sparcdb_result *out);
bool DeprecatedMaterializeResult(sparcdb_result *result);
sparcdb_statement_type StatementTypeToC(sparcdb::StatementType statement_type);
} // namespace sparcdb
