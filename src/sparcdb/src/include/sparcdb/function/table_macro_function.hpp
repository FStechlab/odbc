//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/table_macro_function.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/macro_function.hpp"
#include "sparcdb/parser/query_node.hpp"
#include "sparcdb/function/function.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/expression_binder.hpp"
#include "sparcdb/parser/expression/constant_expression.hpp"

namespace sparcdb {

class TableMacroFunction : public MacroFunction {
public:
	static constexpr const MacroType TYPE = MacroType::TABLE_MACRO;

public:
	explicit TableMacroFunction(unique_ptr<QueryNode> query_node);
	TableMacroFunction(void);

	//! The main query node
	unique_ptr<QueryNode> query_node;

public:
	unique_ptr<MacroFunction> Copy() const override;

	string ToSQL() const override;

	void Serialize(Serializer &serializer) const override;
	static unique_ptr<MacroFunction> Deserialize(Deserializer &deserializer);
};

} // namespace sparcdb
