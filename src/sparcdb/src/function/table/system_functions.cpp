#include "sparcdb/function/table/system_functions.hpp"
#include "sparcdb/parser/parsed_data/create_view_info.hpp"
#include "sparcdb/parser/query_node/select_node.hpp"
#include "sparcdb/parser/expression/star_expression.hpp"
#include "sparcdb/parser/tableref/table_function_ref.hpp"
#include "sparcdb/parser/expression/function_expression.hpp"
#include "sparcdb/catalog/catalog.hpp"

namespace sparcdb {

void BuiltinFunctions::RegisterSQLiteFunctions() {
	PragmaVersion::RegisterFunction(*this);
	PragmaPlatform::RegisterFunction(*this);
	PragmaCollations::RegisterFunction(*this);
	PragmaTableInfo::RegisterFunction(*this);
	PragmaStorageInfo::RegisterFunction(*this);
	PragmaMetadataInfo::RegisterFunction(*this);
	PragmaDatabaseSize::RegisterFunction(*this);
	PragmaUserAgent::RegisterFunction(*this);

	SparcDBColumnsFun::RegisterFunction(*this);
	SparcDBConstraintsFun::RegisterFunction(*this);
	SparcDBDatabasesFun::RegisterFunction(*this);
	SparcDBFunctionsFun::RegisterFunction(*this);
	SparcDBKeywordsFun::RegisterFunction(*this);
	SparcDBPreparedStatementsFun::RegisterFunction(*this);
	SparcDBLogFun::RegisterFunction(*this);
	SparcDBLogContextFun::RegisterFunction(*this);
	SparcDBIndexesFun::RegisterFunction(*this);
	SparcDBSchemasFun::RegisterFunction(*this);
	SparcDBDependenciesFun::RegisterFunction(*this);
	SparcDBExtensionsFun::RegisterFunction(*this);
	SparcDBMemoryFun::RegisterFunction(*this);
	SparcDBExternalFileCacheFun::RegisterFunction(*this);
	SparcDBOptimizersFun::RegisterFunction(*this);
	SparcDBSecretsFun::RegisterFunction(*this);
	SparcDBWhichSecretFun::RegisterFunction(*this);
	SparcDBSecretTypesFun::RegisterFunction(*this);
	SparcDBSequencesFun::RegisterFunction(*this);
	SparcDBSettingsFun::RegisterFunction(*this);
	SparcDBTablesFun::RegisterFunction(*this);
	SparcDBTableSample::RegisterFunction(*this);
	SparcDBTemporaryFilesFun::RegisterFunction(*this);
	SparcDBTypesFun::RegisterFunction(*this);
	SparcDBVariablesFun::RegisterFunction(*this);
	SparcDBViewsFun::RegisterFunction(*this);
	TestAllTypesFun::RegisterFunction(*this);
	TestVectorTypesFun::RegisterFunction(*this);
}

} // namespace sparcdb
