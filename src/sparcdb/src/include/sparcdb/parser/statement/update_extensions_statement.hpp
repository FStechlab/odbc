//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/statement/update_extensions_statement.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_expression.hpp"
#include "sparcdb/parser/sql_statement.hpp"
#include "sparcdb/parser/tableref.hpp"
#include "sparcdb/common/vector.hpp"
#include "sparcdb/parser/query_node.hpp"
#include "sparcdb/parser/parsed_data/update_extensions_info.hpp"

namespace sparcdb {

class UpdateExtensionsStatement : public SQLStatement {
public:
	static constexpr const StatementType TYPE = StatementType::UPDATE_EXTENSIONS_STATEMENT;

public:
	UpdateExtensionsStatement();
	unique_ptr<UpdateExtensionsInfo> info;

protected:
	UpdateExtensionsStatement(const UpdateExtensionsStatement &other);

public:
	string ToString() const override;
	unique_ptr<SQLStatement> Copy() const override;
};

} // namespace sparcdb
