//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/function_set.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/aggregate_function.hpp"
#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/function/table_function.hpp"
#include "sparcdb/function/pragma_function.hpp"

namespace sparcdb {

template <class T>
class FunctionSet {
public:
	explicit FunctionSet(string name) : name(std::move(name)) {
	}

	//! The name of the function set
	string name;
	//! The set of functions.
	vector<T> functions;

public:
	void AddFunction(T function) {
		functions.push_back(std::move(function));
	}
	idx_t Size() {
		return functions.size();
	}
	T GetFunctionByOffset(idx_t offset) {
		D_ASSERT(offset < functions.size());
		return functions[offset];
	}
	T &GetFunctionReferenceByOffset(idx_t offset) {
		D_ASSERT(offset < functions.size());
		return functions[offset];
	}
	bool MergeFunctionSet(FunctionSet<T> new_functions, bool override = false) {
		D_ASSERT(!new_functions.functions.empty());
		for (auto &new_func : new_functions.functions) {
			bool overwritten = false;
			for (auto &func : functions) {
				if (new_func.Equal(func)) {
					// function overload already exists
					if (override) {
						// override it
						overwritten = true;
						func = new_func;
					} else {
						// throw an error
						return false;
					}
					break;
				}
			}
			if (!overwritten) {
				functions.push_back(new_func);
			}
		}
		return true;
	}
};

class ScalarFunctionSet : public FunctionSet<ScalarFunction> {
public:
	SPARCDB_API explicit ScalarFunctionSet();
	SPARCDB_API explicit ScalarFunctionSet(string name);
	SPARCDB_API explicit ScalarFunctionSet(ScalarFunction fun);

	SPARCDB_API ScalarFunction GetFunctionByArguments(ClientContext &context, const vector<LogicalType> &arguments);
};

class AggregateFunctionSet : public FunctionSet<AggregateFunction> {
public:
	SPARCDB_API explicit AggregateFunctionSet();
	SPARCDB_API explicit AggregateFunctionSet(string name);
	SPARCDB_API explicit AggregateFunctionSet(AggregateFunction fun);

	SPARCDB_API AggregateFunction GetFunctionByArguments(ClientContext &context, const vector<LogicalType> &arguments);
};

class TableFunctionSet : public FunctionSet<TableFunction> {
public:
	SPARCDB_API explicit TableFunctionSet(string name);
	SPARCDB_API explicit TableFunctionSet(TableFunction fun);

	TableFunction GetFunctionByArguments(ClientContext &context, const vector<LogicalType> &arguments);
};

class PragmaFunctionSet : public FunctionSet<PragmaFunction> {
public:
	SPARCDB_API explicit PragmaFunctionSet(string name);
	SPARCDB_API explicit PragmaFunctionSet(PragmaFunction fun);
};

} // namespace sparcdb
