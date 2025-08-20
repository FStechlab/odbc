#include "sparcdb/function/table/system_functions.hpp"

#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/catalog/catalog_entry/table_catalog_entry.hpp"
#include "sparcdb/catalog/catalog_entry/view_catalog_entry.hpp"
#include "sparcdb/parser/qualified_name.hpp"
#include "sparcdb/parser/constraints/not_null_constraint.hpp"
#include "sparcdb/parser/constraints/unique_constraint.hpp"
#include "sparcdb/planner/expression/bound_parameter_expression.hpp"
#include "sparcdb/planner/binder.hpp"

#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/limits.hpp"

#include <algorithm>

namespace sparcdb {

struct SparcDBTableSampleFunctionData : public TableFunctionData {
	explicit SparcDBTableSampleFunctionData(CatalogEntry &entry_p) : entry(entry_p) {
	}
	CatalogEntry &entry;
};

struct SparcDBTableSampleOperatorData : public GlobalTableFunctionState {
	SparcDBTableSampleOperatorData() : sample_offset(0) {
		sample = nullptr;
	}
	idx_t sample_offset;
	unique_ptr<BlockingSample> sample;
};

static unique_ptr<FunctionData> SparcDBTableSampleBind(ClientContext &context, TableFunctionBindInput &input,
                                                      vector<LogicalType> &return_types, vector<string> &names) {

	// look up the table name in the catalog
	auto qname = QualifiedName::Parse(input.inputs[0].GetValue<string>());
	Binder::BindSchemaOrCatalog(context, qname.catalog, qname.schema);

	auto &entry = Catalog::GetEntry<TableCatalogEntry>(context, qname.catalog, qname.schema, qname.name);
	if (entry.type != CatalogType::TABLE_ENTRY) {
		throw NotImplementedException("Invalid Catalog type passed to table_sample()");
	}
	auto &table_entry = entry.Cast<TableCatalogEntry>();
	auto types = table_entry.GetTypes();
	for (auto &type : types) {
		return_types.push_back(type);
	}
	for (idx_t i = 0; i < types.size(); i++) {
		auto logical_index = LogicalIndex(i);
		auto &col = table_entry.GetColumn(logical_index);
		names.push_back(col.GetName());
	}

	return make_uniq<SparcDBTableSampleFunctionData>(entry);
}

unique_ptr<GlobalTableFunctionState> SparcDBTableSampleInit(ClientContext &context, TableFunctionInitInput &input) {
	return make_uniq<SparcDBTableSampleOperatorData>();
}

static void SparcDBTableSampleTable(ClientContext &context, SparcDBTableSampleOperatorData &data,
                                   TableCatalogEntry &table, DataChunk &output) {
	// if table has statistics.
	// copy the sample of statistics into the output chunk
	if (!data.sample) {
		data.sample = table.GetSample();
	}
	if (data.sample) {
		auto sample_chunk = data.sample->GetChunk();
		if (sample_chunk) {
			sample_chunk->Copy(output, 0);
			data.sample_offset += sample_chunk->size();
		}
	}
}

static void SparcDBTableSampleFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	auto &bind_data = data_p.bind_data->Cast<SparcDBTableSampleFunctionData>();
	auto &state = data_p.global_state->Cast<SparcDBTableSampleOperatorData>();
	switch (bind_data.entry.type) {
	case CatalogType::TABLE_ENTRY:
		SparcDBTableSampleTable(context, state, bind_data.entry.Cast<TableCatalogEntry>(), output);
		break;
	default:
		throw NotImplementedException("Unimplemented catalog type for pragma_table_sample");
	}
}

void SparcDBTableSample::RegisterFunction(BuiltinFunctions &set) {
	set.AddFunction(TableFunction("sparcdb_table_sample", {LogicalType::VARCHAR}, SparcDBTableSampleFunction,
	                              SparcDBTableSampleBind, SparcDBTableSampleInit));
}

} // namespace sparcdb
