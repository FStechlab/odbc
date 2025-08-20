//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/relation/read_csv_relation.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/execution/operator/csv_scanner/csv_reader_options.hpp"
#include "sparcdb/main/relation/table_function_relation.hpp"
#include "sparcdb/common/shared_ptr.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"

namespace sparcdb {

class ReadCSVRelation : public TableFunctionRelation {
public:
	ReadCSVRelation(const shared_ptr<ClientContext> &context, const vector<string> &csv_files,
	                named_parameter_map_t &&options, string alias = string());

	string alias;

protected:
	void InitializeAlias(const vector<string> &input);

public:
	string GetAlias() override;
};

} // namespace sparcdb
