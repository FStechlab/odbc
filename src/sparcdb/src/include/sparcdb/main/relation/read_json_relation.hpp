#pragma once

#include "sparcdb/main/relation/table_function_relation.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/common/named_parameter_map.hpp"
#include "sparcdb/parser/column_definition.hpp"
#include "sparcdb/common/string.hpp"
#include "sparcdb/common/vector.hpp"

namespace sparcdb {

class ReadJSONRelation : public TableFunctionRelation {
public:
	ReadJSONRelation(const shared_ptr<ClientContext> &context, string json_file, named_parameter_map_t options,
	                 bool auto_detect, string alias = "");
	ReadJSONRelation(const shared_ptr<ClientContext> &context, vector<string> &json_file, named_parameter_map_t options,
	                 bool auto_detect, string alias = "");
	~ReadJSONRelation() override;
	string json_file;
	string alias;

public:
	string GetAlias() override;

private:
	void InitializeAlias(const vector<string> &input);
};

} // namespace sparcdb
