//===----------------------------------------------------------------------===//
//                         SparcDB
//
// postgres_parser.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include <string>
#include <vector>
#include "nodes/pg_list.hpp"
#include "pg_simplified_token.hpp"
#include "sparcdb/common/vector.hpp"

namespace sparcdb {
class PostgresParser {
public:
	PostgresParser();
	~PostgresParser();

	bool success;
	sparcdb_libpgquery::PGList *parse_tree;
	std::string error_message;
	int error_location;
public:
	void Parse(const std::string &query);
	static sparcdb::vector<sparcdb_libpgquery::PGSimplifiedToken> Tokenize(const std::string &query);

	static sparcdb_libpgquery::PGKeywordCategory IsKeyword(const std::string &text);
	static sparcdb::vector<sparcdb_libpgquery::PGKeyword> KeywordList();

	static void SetPreserveIdentifierCase(bool downcase);
};

}
