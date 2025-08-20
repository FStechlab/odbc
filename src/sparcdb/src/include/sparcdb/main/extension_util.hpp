//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/extension_util.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"
#include "sparcdb/function/cast/cast_function_set.hpp"
#include "sparcdb/function/function_set.hpp"
#include "sparcdb/main/secret/secret.hpp"
#include "sparcdb/parser/parsed_data/create_type_info.hpp"
#include "sparcdb/main/extension_install_info.hpp"

namespace sparcdb {
struct CreateMacroInfo;
struct CreateCollationInfo;
struct CreateAggregateFunctionInfo;
struct CreateScalarFunctionInfo;
struct CreateTableFunctionInfo;
class DatabaseInstance;

//! The ExtensionUtil class contains methods that are useful for extensions
class ExtensionUtil {
public:
	//! Register a new SparcDB extension
	SPARCDB_API static void RegisterExtension(DatabaseInstance &db, const string &name, const ExtensionLoadedInfo &info);
	//! Register a new scalar function - merge overloads if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, ScalarFunction function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, ScalarFunctionSet function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CreateScalarFunctionInfo info);
	//! Register a new aggregate function - merge overloads if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, AggregateFunction function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, AggregateFunctionSet function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CreateAggregateFunctionInfo info);
	//! Register a new table function - merge overloads if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, TableFunction function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, TableFunctionSet function);
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CreateTableFunctionInfo info);
	//! Register a new pragma function - throw an exception if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, PragmaFunction function);
	//! Register a new pragma function set - throw an exception if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, PragmaFunctionSet function);

	//! Register a CreateSecretFunction
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CreateSecretFunction function);

	//! Register a new copy function - throw an exception if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CopyFunction function);
	//! Register a new macro function - throw an exception if the function already exists
	SPARCDB_API static void RegisterFunction(DatabaseInstance &db, CreateMacroInfo &info);

	//! Register a new collation
	SPARCDB_API static void RegisterCollation(DatabaseInstance &db, CreateCollationInfo &info);

	//! Returns a reference to the function in the catalog - throws an exception if it does not exist
	SPARCDB_API static ScalarFunctionCatalogEntry &GetFunction(DatabaseInstance &db, const string &name);
	SPARCDB_API static TableFunctionCatalogEntry &GetTableFunction(DatabaseInstance &db, const string &name);
	SPARCDB_API static optional_ptr<CatalogEntry> TryGetFunction(DatabaseInstance &db, const string &name);
	SPARCDB_API static optional_ptr<CatalogEntry> TryGetTableFunction(DatabaseInstance &db, const string &name);

	//! Add a function overload
	SPARCDB_API static void AddFunctionOverload(DatabaseInstance &db, ScalarFunction function);
	SPARCDB_API static void AddFunctionOverload(DatabaseInstance &db, ScalarFunctionSet function);
	SPARCDB_API static void AddFunctionOverload(DatabaseInstance &db, TableFunctionSet function);

	//! Registers a new type
	SPARCDB_API static void RegisterType(DatabaseInstance &db, string type_name, LogicalType type,
	                                    bind_logical_type_function_t bind_function = nullptr);

	//! Registers a new secret type
	SPARCDB_API static void RegisterSecretType(DatabaseInstance &db, SecretType secret_type);

	//! Registers a cast between two types
	SPARCDB_API static void RegisterCastFunction(DatabaseInstance &db, const LogicalType &source,
	                                            const LogicalType &target, BoundCastInfo function,
	                                            int64_t implicit_cast_cost = -1);
};

} // namespace sparcdb
