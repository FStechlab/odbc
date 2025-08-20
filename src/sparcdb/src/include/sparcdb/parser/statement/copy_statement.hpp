//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/statement/copy_statement.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/copy_info.hpp"
#include "sparcdb/parser/query_node.hpp"
#include "sparcdb/parser/sql_statement.hpp"

namespace sparcdb {

enum class CopyToType : uint8_t { COPY_TO_FILE, EXPORT_DATABASE };

class CopyStatement : public SQLStatement {
public:
	static constexpr const StatementType TYPE = StatementType::COPY_STATEMENT;

public:
	CopyStatement();

	unique_ptr<CopyInfo> info;

	string ToString() const override;

protected:
	CopyStatement(const CopyStatement &other);

public:
	SPARCDB_API unique_ptr<SQLStatement> Copy() const override;

private:
};
} // namespace sparcdb
