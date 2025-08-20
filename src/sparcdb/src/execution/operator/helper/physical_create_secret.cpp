#include "sparcdb/execution/operator/helper/physical_create_secret.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/main/database.hpp"
#include "sparcdb/main/secret/secret_manager.hpp"

namespace sparcdb {

SourceResultType PhysicalCreateSecret::GetData(ExecutionContext &context, DataChunk &chunk,
                                               OperatorSourceInput &input) const {
	auto &client = context.client;
	auto &secret_manager = SecretManager::Get(client);

	secret_manager.CreateSecret(client, create_input);

	chunk.SetValue(0, 0, true);
	chunk.SetCardinality(1);

	return SourceResultType::FINISHED;
}

} // namespace sparcdb
