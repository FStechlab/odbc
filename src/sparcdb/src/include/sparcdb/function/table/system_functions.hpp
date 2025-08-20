//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/table/system_functions.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/table_function.hpp"
#include "sparcdb/function/built_in_functions.hpp"

namespace sparcdb {

struct PragmaCollations {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaTableInfo {
	static void GetColumnInfo(TableCatalogEntry &table, const ColumnDefinition &column, DataChunk &output, idx_t index);

	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaStorageInfo {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaMetadataInfo {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaVersion {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaPlatform {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaDatabaseSize {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBSchemasFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBColumnsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBConstraintsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBSecretsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBWhichSecretFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBDatabasesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBDependenciesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBExtensionsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBPreparedStatementsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBFunctionsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBKeywordsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBLogFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBLogContextFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBIndexesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBMemoryFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBExternalFileCacheFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBOptimizersFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBSecretTypesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBSequencesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBSettingsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBTablesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBTableSample {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBTemporaryFilesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBTypesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBVariablesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct SparcDBViewsFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct TestType {
	TestType(LogicalType type_p, string name_p)
	    : type(std::move(type_p)), name(std::move(name_p)), min_value(Value::MinimumValue(type)),
	      max_value(Value::MaximumValue(type)) {
	}
	TestType(LogicalType type_p, string name_p, Value min, Value max)
	    : type(std::move(type_p)), name(std::move(name_p)), min_value(std::move(min)), max_value(std::move(max)) {
	}

	LogicalType type;
	string name;
	Value min_value;
	Value max_value;
};

struct TestAllTypesFun {
	static void RegisterFunction(BuiltinFunctions &set);
	static vector<TestType> GetTestTypes(bool large_enum = false);
};

struct TestVectorTypesFun {
	static void RegisterFunction(BuiltinFunctions &set);
};

struct PragmaUserAgent {
	static void RegisterFunction(BuiltinFunctions &set);
};

} // namespace sparcdb
