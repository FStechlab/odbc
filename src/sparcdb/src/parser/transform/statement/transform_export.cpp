#include "sparcdb/parser/statement/export_statement.hpp"
#include "sparcdb/parser/transformer.hpp"

namespace sparcdb {

unique_ptr<ExportStatement> Transformer::TransformExport(sparcdb_libpgquery::PGExportStmt &stmt) {
	auto info = make_uniq<CopyInfo>();
	info->file_path = stmt.filename;
	info->format = "csv";
	info->is_from = false;
	// handle export options
	TransformCopyOptions(*info, stmt.options);

	auto result = make_uniq<ExportStatement>(std::move(info));
	if (stmt.database) {
		result->database = stmt.database;
	}
	return result;
}

} // namespace sparcdb
