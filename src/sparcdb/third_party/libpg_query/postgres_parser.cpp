#include "postgres_parser.hpp"

#include "pg_functions.hpp"
#include "parser/parser.hpp"
#include "parser/scansup.hpp"
#include "common/keywords.hpp"

namespace sparcdb {

PostgresParser::PostgresParser() : success(false), parse_tree(nullptr), error_message(""), error_location(0) {}

void PostgresParser::Parse(const std::string &query) {
	sparcdb_libpgquery::pg_parser_init();
	sparcdb_libpgquery::parse_result res;
	pg_parser_parse(query.c_str(), &res);
	success = res.success;

	if (success) {
		parse_tree = res.parse_tree;
	} else {
		error_message = std::string(res.error_message);
		error_location = res.error_location;
	}
}

vector<sparcdb_libpgquery::PGSimplifiedToken> PostgresParser::Tokenize(const std::string &query) {
	sparcdb_libpgquery::pg_parser_init();
	auto tokens = sparcdb_libpgquery::tokenize(query.c_str());
	sparcdb_libpgquery::pg_parser_cleanup();
	return std::move(tokens);
}

PostgresParser::~PostgresParser()  {
    sparcdb_libpgquery::pg_parser_cleanup();
}

sparcdb_libpgquery::PGKeywordCategory PostgresParser::IsKeyword(const std::string &text) {
	return sparcdb_libpgquery::is_keyword(text.c_str());
}

vector<sparcdb_libpgquery::PGKeyword> PostgresParser::KeywordList() {
	// FIXME: because of this, we might need to change the libpg_query library to use sparcdb::vector
	vector<sparcdb_libpgquery::PGKeyword> tmp(sparcdb_libpgquery::keyword_list());
	return tmp;
}

void PostgresParser::SetPreserveIdentifierCase(bool preserve) {
	sparcdb_libpgquery::set_preserve_identifier_case(preserve);
}

}
