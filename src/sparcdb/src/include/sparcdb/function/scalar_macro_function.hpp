//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/scalar_macro_function.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once
//! The SelectStatement of the view
#include "sparcdb/function/macro_function.hpp"
#include "sparcdb/parser/query_node.hpp"
#include "sparcdb/function/function.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/expression_binder.hpp"
#include "sparcdb/parser/expression/constant_expression.hpp"

namespace sparcdb {

class ScalarMacroFunction : public MacroFunction {
public:
	static constexpr const MacroType TYPE = MacroType::SCALAR_MACRO;

public:
	explicit ScalarMacroFunction(unique_ptr<ParsedExpression> expression);
	ScalarMacroFunction(void);

	//! The macro expression
	unique_ptr<ParsedExpression> expression;

public:
	unique_ptr<MacroFunction> Copy() const override;

	string ToSQL() const override;

	void Serialize(Serializer &serializer) const override;
	static unique_ptr<MacroFunction> Deserialize(Deserializer &deserializer);
};

} // namespace sparcdb
