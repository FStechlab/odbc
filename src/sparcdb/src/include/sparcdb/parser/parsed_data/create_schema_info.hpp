//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parser/parsed_data/create_schema_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/parser/parsed_data/create_info.hpp"

namespace sparcdb {

struct CreateSchemaInfo : public CreateInfo {
	CreateSchemaInfo();

public:
	SPARCDB_API void Serialize(Serializer &serializer) const override;
	SPARCDB_API static unique_ptr<CreateInfo> Deserialize(Deserializer &deserializer);

	unique_ptr<CreateInfo> Copy() const override;
	string ToString() const override;
};

} // namespace sparcdb
