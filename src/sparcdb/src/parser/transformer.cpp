#include "sparcdb/parser/transformer.hpp"

#include "sparcdb/parser/expression/list.hpp"
#include "sparcdb/parser/statement/list.hpp"
#include "sparcdb/parser/tableref/emptytableref.hpp"
#include "sparcdb/parser/query_node/select_node.hpp"
#include "sparcdb/parser/query_node/cte_node.hpp"
#include "sparcdb/parser/parser_options.hpp"

namespace sparcdb {

Transformer::Transformer(ParserOptions &options)
    : parent(nullptr), options(options), stack_depth(DConstants::INVALID_INDEX) {
}

Transformer::Transformer(Transformer &parent)
    : parent(&parent), options(parent.options), stack_depth(DConstants::INVALID_INDEX) {
}

Transformer::~Transformer() {
}

void Transformer::Clear() {
	ClearParameters();
	pivot_entries.clear();
}

bool Transformer::TransformParseTree(sparcdb_libpgquery::PGList *tree, vector<unique_ptr<SQLStatement>> &statements) {
	InitializeStackCheck();
	for (auto entry = tree->head; entry != nullptr; entry = entry->next) {
		Clear();
		auto n = PGPointerCast<sparcdb_libpgquery::PGNode>(entry->data.ptr_value);
		auto stmt = TransformStatement(*n);
		D_ASSERT(stmt);
		if (HasPivotEntries()) {
			stmt = CreatePivotStatement(std::move(stmt));
		}
		statements.push_back(std::move(stmt));
	}
	return true;
}

void Transformer::InitializeStackCheck() {
	stack_depth = 0;
}

StackChecker<Transformer> Transformer::StackCheck(idx_t extra_stack) {
	auto &root = RootTransformer();
	D_ASSERT(root.stack_depth != DConstants::INVALID_INDEX);
	if (root.stack_depth + extra_stack >= options.max_expression_depth) {
		throw ParserException("Max expression depth limit of %lld exceeded. Use \"SET max_expression_depth TO x\" to "
		                      "increase the maximum expression depth.",
		                      options.max_expression_depth);
	}
	return StackChecker<Transformer>(root, extra_stack);
}

unique_ptr<SQLStatement> Transformer::TransformStatement(sparcdb_libpgquery::PGNode &stmt) {
	auto result = TransformStatementInternal(stmt);
	if (!named_param_map.empty()) {
		// Avoid overriding a previous move with nothing
		result->named_param_map = named_param_map;
	}
	return result;
}

Transformer &Transformer::RootTransformer() {
	reference<Transformer> node = *this;
	while (node.get().parent) {
		node = *node.get().parent;
	}
	return node.get();
}

const Transformer &Transformer::RootTransformer() const {
	reference<const Transformer> node = *this;
	while (node.get().parent) {
		node = *node.get().parent;
	}
	return node.get();
}

idx_t Transformer::ParamCount() const {
	auto &root = RootTransformer();
	return root.prepared_statement_parameter_index;
}

void Transformer::SetParamCount(idx_t new_count) {
	auto &root = RootTransformer();
	root.prepared_statement_parameter_index = new_count;
}

void Transformer::ClearParameters() {
	auto &root = RootTransformer();
	root.prepared_statement_parameter_index = 0;
	root.named_param_map.clear();
}

static void ParamTypeCheck(PreparedParamType last_type, PreparedParamType new_type) {
	// Mixing positional/auto-increment and named parameters is not supported
	if (last_type == PreparedParamType::INVALID) {
		return;
	}
	if (last_type == PreparedParamType::NAMED) {
		if (new_type != PreparedParamType::NAMED) {
			throw NotImplementedException("Mixing named and positional parameters is not supported yet");
		}
	}
	if (last_type != PreparedParamType::NAMED) {
		if (new_type == PreparedParamType::NAMED) {
			throw NotImplementedException("Mixing named and positional parameters is not supported yet");
		}
	}
}

void Transformer::SetParam(const string &identifier, idx_t index, PreparedParamType type) {
	auto &root = RootTransformer();
	ParamTypeCheck(root.last_param_type, type);
	root.last_param_type = type;
	D_ASSERT(!root.named_param_map.count(identifier));
	root.named_param_map[identifier] = index;
}

bool Transformer::GetParam(const string &identifier, idx_t &index, PreparedParamType type) {
	auto &root = RootTransformer();
	ParamTypeCheck(root.last_param_type, type);
	auto entry = root.named_param_map.find(identifier);
	if (entry == root.named_param_map.end()) {
		return false;
	}
	index = entry->second;
	return true;
}

unique_ptr<SQLStatement> Transformer::TransformStatementInternal(sparcdb_libpgquery::PGNode &stmt) {
	switch (stmt.type) {
	case sparcdb_libpgquery::T_PGRawStmt: {
		auto &raw_stmt = PGCast<sparcdb_libpgquery::PGRawStmt>(stmt);
		auto result = TransformStatement(*raw_stmt.stmt);
		if (result) {
			result->stmt_location = NumericCast<idx_t>(raw_stmt.stmt_location);
			result->stmt_length = NumericCast<idx_t>(raw_stmt.stmt_len);
		}
		return result;
	}
	case sparcdb_libpgquery::T_PGSelectStmt:
		return TransformSelectStmt(PGCast<sparcdb_libpgquery::PGSelectStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateStmt:
		return TransformCreateTable(PGCast<sparcdb_libpgquery::PGCreateStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateSchemaStmt:
		return TransformCreateSchema(PGCast<sparcdb_libpgquery::PGCreateSchemaStmt>(stmt));
	case sparcdb_libpgquery::T_PGViewStmt:
		return TransformCreateView(PGCast<sparcdb_libpgquery::PGViewStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateSeqStmt:
		return TransformCreateSequence(PGCast<sparcdb_libpgquery::PGCreateSeqStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateFunctionStmt:
		return TransformCreateFunction(PGCast<sparcdb_libpgquery::PGCreateFunctionStmt>(stmt));
	case sparcdb_libpgquery::T_PGDropStmt:
		return TransformDrop(PGCast<sparcdb_libpgquery::PGDropStmt>(stmt));
	case sparcdb_libpgquery::T_PGInsertStmt:
		return TransformInsert(PGCast<sparcdb_libpgquery::PGInsertStmt>(stmt));
	case sparcdb_libpgquery::T_PGCopyStmt:
		return TransformCopy(PGCast<sparcdb_libpgquery::PGCopyStmt>(stmt));
	case sparcdb_libpgquery::T_PGTransactionStmt:
		return TransformTransaction(PGCast<sparcdb_libpgquery::PGTransactionStmt>(stmt));
	case sparcdb_libpgquery::T_PGDeleteStmt:
		return TransformDelete(PGCast<sparcdb_libpgquery::PGDeleteStmt>(stmt));
	case sparcdb_libpgquery::T_PGUpdateStmt:
		return TransformUpdate(PGCast<sparcdb_libpgquery::PGUpdateStmt>(stmt));
	case sparcdb_libpgquery::T_PGUpdateExtensionsStmt:
		return TransformUpdateExtensions(PGCast<sparcdb_libpgquery::PGUpdateExtensionsStmt>(stmt));
	case sparcdb_libpgquery::T_PGIndexStmt:
		return TransformCreateIndex(PGCast<sparcdb_libpgquery::PGIndexStmt>(stmt));
	case sparcdb_libpgquery::T_PGAlterTableStmt:
		return TransformAlter(PGCast<sparcdb_libpgquery::PGAlterTableStmt>(stmt));
	case sparcdb_libpgquery::T_PGRenameStmt:
		return TransformRename(PGCast<sparcdb_libpgquery::PGRenameStmt>(stmt));
	case sparcdb_libpgquery::T_PGPrepareStmt:
		return TransformPrepare(PGCast<sparcdb_libpgquery::PGPrepareStmt>(stmt));
	case sparcdb_libpgquery::T_PGExecuteStmt:
		return TransformExecute(PGCast<sparcdb_libpgquery::PGExecuteStmt>(stmt));
	case sparcdb_libpgquery::T_PGDeallocateStmt:
		return TransformDeallocate(PGCast<sparcdb_libpgquery::PGDeallocateStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateTableAsStmt:
		return TransformCreateTableAs(PGCast<sparcdb_libpgquery::PGCreateTableAsStmt>(stmt));
	case sparcdb_libpgquery::T_PGPragmaStmt:
		return TransformPragma(PGCast<sparcdb_libpgquery::PGPragmaStmt>(stmt));
	case sparcdb_libpgquery::T_PGExportStmt:
		return TransformExport(PGCast<sparcdb_libpgquery::PGExportStmt>(stmt));
	case sparcdb_libpgquery::T_PGImportStmt:
		return TransformImport(PGCast<sparcdb_libpgquery::PGImportStmt>(stmt));
	case sparcdb_libpgquery::T_PGExplainStmt:
		return TransformExplain(PGCast<sparcdb_libpgquery::PGExplainStmt>(stmt));
	case sparcdb_libpgquery::T_PGVacuumStmt:
		return TransformVacuum(PGCast<sparcdb_libpgquery::PGVacuumStmt>(stmt));
	case sparcdb_libpgquery::T_PGVariableShowStmt:
		return TransformShowStmt(PGCast<sparcdb_libpgquery::PGVariableShowStmt>(stmt));
	case sparcdb_libpgquery::T_PGVariableShowSelectStmt:
		return TransformShowSelectStmt(PGCast<sparcdb_libpgquery::PGVariableShowSelectStmt>(stmt));
	case sparcdb_libpgquery::T_PGCallStmt:
		return TransformCall(PGCast<sparcdb_libpgquery::PGCallStmt>(stmt));
	case sparcdb_libpgquery::T_PGVariableSetStmt:
		return TransformSet(PGCast<sparcdb_libpgquery::PGVariableSetStmt>(stmt));
	case sparcdb_libpgquery::T_PGCheckPointStmt:
		return TransformCheckpoint(PGCast<sparcdb_libpgquery::PGCheckPointStmt>(stmt));
	case sparcdb_libpgquery::T_PGLoadStmt:
		return TransformLoad(PGCast<sparcdb_libpgquery::PGLoadStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateTypeStmt:
		return TransformCreateType(PGCast<sparcdb_libpgquery::PGCreateTypeStmt>(stmt));
	case sparcdb_libpgquery::T_PGAlterSeqStmt:
		return TransformAlterSequence(PGCast<sparcdb_libpgquery::PGAlterSeqStmt>(stmt));
	case sparcdb_libpgquery::T_PGAttachStmt:
		return TransformAttach(PGCast<sparcdb_libpgquery::PGAttachStmt>(stmt));
	case sparcdb_libpgquery::T_PGDetachStmt:
		return TransformDetach(PGCast<sparcdb_libpgquery::PGDetachStmt>(stmt));
	case sparcdb_libpgquery::T_PGUseStmt:
		return TransformUse(PGCast<sparcdb_libpgquery::PGUseStmt>(stmt));
	case sparcdb_libpgquery::T_PGCopyDatabaseStmt:
		return TransformCopyDatabase(PGCast<sparcdb_libpgquery::PGCopyDatabaseStmt>(stmt));
	case sparcdb_libpgquery::T_PGCreateSecretStmt:
		return TransformSecret(PGCast<sparcdb_libpgquery::PGCreateSecretStmt>(stmt));
	case sparcdb_libpgquery::T_PGDropSecretStmt:
		return TransformDropSecret(PGCast<sparcdb_libpgquery::PGDropSecretStmt>(stmt));
	case sparcdb_libpgquery::T_PGCommentOnStmt:
		return TransformCommentOn(PGCast<sparcdb_libpgquery::PGCommentOnStmt>(stmt));
	default:
		throw NotImplementedException(NodetypeToString(stmt.type));
	}
}

unique_ptr<QueryNode> Transformer::TransformMaterializedCTE(unique_ptr<QueryNode> root) {
	// Extract materialized CTEs from cte_map
	vector<unique_ptr<CTENode>> materialized_ctes;

	for (auto &cte : root->cte_map.map) {
		auto &cte_entry = cte.second;
		if (cte_entry->materialized == CTEMaterialize::CTE_MATERIALIZE_ALWAYS) {
			auto mat_cte = make_uniq<CTENode>();
			mat_cte->ctename = cte.first;
			mat_cte->query = cte_entry->query->node->Copy();
			mat_cte->aliases = cte_entry->aliases;
			materialized_ctes.push_back(std::move(mat_cte));
		}
	}

	while (!materialized_ctes.empty()) {
		unique_ptr<CTENode> node_result;
		node_result = std::move(materialized_ctes.back());
		node_result->cte_map = root->cte_map.Copy();
		node_result->child = std::move(root);
		root = std::move(node_result);
		materialized_ctes.pop_back();
	}

	return root;
}

void Transformer::SetQueryLocation(ParsedExpression &expr, int query_location) {
	if (query_location < 0) {
		return;
	}
	expr.SetQueryLocation(optional_idx(static_cast<idx_t>(query_location)));
}

void Transformer::SetQueryLocation(TableRef &ref, int query_location) {
	if (query_location < 0) {
		return;
	}
	ref.query_location = optional_idx(static_cast<idx_t>(query_location));
}

} // namespace sparcdb
