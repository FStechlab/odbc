#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/parser/parsed_data/create_type_info.hpp"
#include "sparcdb/common/type_visitor.hpp"
#include "sparcdb/common/helper.hpp"

namespace sparcdb {

struct CCustomType {
	unique_ptr<LogicalType> base_type;
	string name;
};

} // namespace sparcdb

static bool AssertLogicalTypeId(sparcdb_logical_type type, sparcdb::LogicalTypeId type_id) {
	if (!type) {
		return false;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.id() != type_id) {
		return false;
	}
	return true;
}

static bool AssertInternalType(sparcdb_logical_type type, sparcdb::PhysicalType physical_type) {
	if (!type) {
		return false;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.InternalType() != physical_type) {
		return false;
	}
	return true;
}

sparcdb_logical_type sparcdb_create_logical_type(sparcdb_type type) {
	if (type == SPARCDB_TYPE_DECIMAL || type == SPARCDB_TYPE_ENUM || type == SPARCDB_TYPE_LIST ||
	    type == SPARCDB_TYPE_STRUCT || type == SPARCDB_TYPE_MAP || type == SPARCDB_TYPE_ARRAY ||
	    type == SPARCDB_TYPE_UNION) {
		type = SPARCDB_TYPE_INVALID;
	}

	auto cpp_type = sparcdb::ConvertCTypeToCPP(type);
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(cpp_type));
}

sparcdb_logical_type sparcdb_create_list_type(sparcdb_logical_type type) {
	if (!type) {
		return nullptr;
	}
	sparcdb::LogicalType *logical_type = new sparcdb::LogicalType;
	*logical_type = sparcdb::LogicalType::LIST(*reinterpret_cast<sparcdb::LogicalType *>(type));
	return reinterpret_cast<sparcdb_logical_type>(logical_type);
}

sparcdb_logical_type sparcdb_create_array_type(sparcdb_logical_type type, idx_t array_size) {
	if (!type) {
		return nullptr;
	}
	if (array_size >= sparcdb::ArrayType::MAX_ARRAY_SIZE) {
		return nullptr;
	}
	sparcdb::LogicalType *ltype = new sparcdb::LogicalType;
	*ltype = sparcdb::LogicalType::ARRAY(*reinterpret_cast<sparcdb::LogicalType *>(type), array_size);
	return reinterpret_cast<sparcdb_logical_type>(ltype);
}

sparcdb_logical_type sparcdb_create_union_type(sparcdb_logical_type *member_types_p, const char **member_names,
                                             idx_t member_count) {
	if (!member_types_p || !member_names) {
		return nullptr;
	}
	sparcdb::LogicalType **member_types = reinterpret_cast<sparcdb::LogicalType **>(member_types_p);
	sparcdb::LogicalType *mtype = new sparcdb::LogicalType;
	sparcdb::child_list_t<sparcdb::LogicalType> members;

	for (idx_t i = 0; i < member_count; i++) {
		members.push_back(make_pair(member_names[i], *member_types[i]));
	}
	*mtype = sparcdb::LogicalType::UNION(members);
	return reinterpret_cast<sparcdb_logical_type>(mtype);
}

sparcdb_logical_type sparcdb_create_struct_type(sparcdb_logical_type *member_types_p, const char **member_names,
                                              idx_t member_count) {
	if (!member_types_p || !member_names) {
		return nullptr;
	}
	sparcdb::LogicalType **member_types = (sparcdb::LogicalType **)member_types_p;
	for (idx_t i = 0; i < member_count; i++) {
		if (!member_names[i] || !member_types[i]) {
			return nullptr;
		}
	}

	sparcdb::LogicalType *mtype = new sparcdb::LogicalType;
	sparcdb::child_list_t<sparcdb::LogicalType> members;

	for (idx_t i = 0; i < member_count; i++) {
		members.push_back(make_pair(member_names[i], *member_types[i]));
	}
	*mtype = sparcdb::LogicalType::STRUCT(members);
	return reinterpret_cast<sparcdb_logical_type>(mtype);
}

sparcdb_logical_type sparcdb_create_enum_type(const char **member_names, idx_t member_count) {
	if (!member_names) {
		return nullptr;
	}
	sparcdb::Vector enum_vector(sparcdb::LogicalType::VARCHAR, member_count);
	auto enum_vector_ptr = sparcdb::FlatVector::GetData<sparcdb::string_t>(enum_vector);

	for (idx_t i = 0; i < member_count; i++) {
		if (!member_names[i]) {
			return nullptr;
		}
		enum_vector_ptr[i] = sparcdb::StringVector::AddStringOrBlob(enum_vector, member_names[i]);
	}

	sparcdb::LogicalType *mtype = new sparcdb::LogicalType;
	*mtype = sparcdb::LogicalType::ENUM(enum_vector, member_count);
	return reinterpret_cast<sparcdb_logical_type>(mtype);
}

sparcdb_logical_type sparcdb_create_map_type(sparcdb_logical_type key_type, sparcdb_logical_type value_type) {
	if (!key_type || !value_type) {
		return nullptr;
	}
	sparcdb::LogicalType *mtype = new sparcdb::LogicalType;
	*mtype = sparcdb::LogicalType::MAP(*reinterpret_cast<sparcdb::LogicalType *>(key_type),
	                                  *reinterpret_cast<sparcdb::LogicalType *>(value_type));
	return reinterpret_cast<sparcdb_logical_type>(mtype);
}

sparcdb_logical_type sparcdb_create_decimal_type(uint8_t width, uint8_t scale) {
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(sparcdb::LogicalType::DECIMAL(width, scale)));
}

sparcdb_type sparcdb_get_type_id(sparcdb_logical_type type) {
	if (!type) {
		return SPARCDB_TYPE_INVALID;
	}
	auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(type);
	return sparcdb::ConvertCPPTypeToC(*logical_type);
}

void sparcdb_destroy_logical_type(sparcdb_logical_type *type) {
	if (type && *type) {
		auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(*type);
		delete logical_type;
		*type = nullptr;
	}
}

uint8_t sparcdb_decimal_width(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::DECIMAL)) {
		return 0;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return sparcdb::DecimalType::GetWidth(logical_type);
}

uint8_t sparcdb_decimal_scale(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::DECIMAL)) {
		return 0;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return sparcdb::DecimalType::GetScale(logical_type);
}

sparcdb_type sparcdb_decimal_internal_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::DECIMAL)) {
		return SPARCDB_TYPE_INVALID;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	switch (logical_type.InternalType()) {
	case sparcdb::PhysicalType::INT16:
		return SPARCDB_TYPE_SMALLINT;
	case sparcdb::PhysicalType::INT32:
		return SPARCDB_TYPE_INTEGER;
	case sparcdb::PhysicalType::INT64:
		return SPARCDB_TYPE_BIGINT;
	case sparcdb::PhysicalType::INT128:
		return SPARCDB_TYPE_HUGEINT;
	default:
		return SPARCDB_TYPE_INVALID;
	}
}

sparcdb_type sparcdb_enum_internal_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::ENUM)) {
		return SPARCDB_TYPE_INVALID;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	switch (logical_type.InternalType()) {
	case sparcdb::PhysicalType::UINT8:
		return SPARCDB_TYPE_UTINYINT;
	case sparcdb::PhysicalType::UINT16:
		return SPARCDB_TYPE_USMALLINT;
	case sparcdb::PhysicalType::UINT32:
		return SPARCDB_TYPE_UINTEGER;
	default:
		return SPARCDB_TYPE_INVALID;
	}
}

uint32_t sparcdb_enum_dictionary_size(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::ENUM)) {
		return 0;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return sparcdb::NumericCast<uint32_t>(sparcdb::EnumType::GetSize(logical_type));
}

char *sparcdb_enum_dictionary_value(sparcdb_logical_type type, idx_t index) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::ENUM)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	auto &vector = sparcdb::EnumType::GetValuesInsertOrder(logical_type);
	auto value = vector.GetValue(index);
	return strdup(sparcdb::StringValue::Get(value).c_str());
}

sparcdb_logical_type sparcdb_list_type_child_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::LIST) &&
	    !AssertLogicalTypeId(type, sparcdb::LogicalTypeId::MAP)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.id() != sparcdb::LogicalTypeId::LIST && logical_type.id() != sparcdb::LogicalTypeId::MAP) {
		return nullptr;
	}
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(sparcdb::ListType::GetChildType(logical_type)));
}

sparcdb_logical_type sparcdb_array_type_child_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::ARRAY)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.id() != sparcdb::LogicalTypeId::ARRAY) {
		return nullptr;
	}
	return reinterpret_cast<sparcdb_logical_type>(
	    new sparcdb::LogicalType(sparcdb::ArrayType::GetChildType(logical_type)));
}

idx_t sparcdb_array_type_array_size(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::ARRAY)) {
		return 0;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.id() != sparcdb::LogicalTypeId::ARRAY) {
		return 0;
	}
	return sparcdb::ArrayType::GetSize(logical_type);
}

sparcdb_logical_type sparcdb_map_type_key_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::MAP)) {
		return nullptr;
	}
	auto &mtype = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (mtype.id() != sparcdb::LogicalTypeId::MAP) {
		return nullptr;
	}
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(sparcdb::MapType::KeyType(mtype)));
}

sparcdb_logical_type sparcdb_map_type_value_type(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::MAP)) {
		return nullptr;
	}
	auto &mtype = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (mtype.id() != sparcdb::LogicalTypeId::MAP) {
		return nullptr;
	}
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(sparcdb::MapType::ValueType(mtype)));
}

idx_t sparcdb_struct_type_child_count(sparcdb_logical_type type) {
	if (!AssertInternalType(type, sparcdb::PhysicalType::STRUCT)) {
		return 0;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return sparcdb::StructType::GetChildCount(logical_type);
}

idx_t sparcdb_union_type_member_count(sparcdb_logical_type type) {
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::UNION)) {
		return 0;
	}
	idx_t member_count = sparcdb_struct_type_child_count(type);
	if (member_count != 0) {
		member_count--;
	}
	return member_count;
}

char *sparcdb_union_type_member_name(sparcdb_logical_type type, idx_t index) {
	if (!AssertInternalType(type, sparcdb::PhysicalType::STRUCT)) {
		return nullptr;
	}
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::UNION)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return strdup(sparcdb::UnionType::GetMemberName(logical_type, index).c_str());
}

sparcdb_logical_type sparcdb_union_type_member_type(sparcdb_logical_type type, idx_t index) {
	if (!AssertInternalType(type, sparcdb::PhysicalType::STRUCT)) {
		return nullptr;
	}
	if (!AssertLogicalTypeId(type, sparcdb::LogicalTypeId::UNION)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return reinterpret_cast<sparcdb_logical_type>(
	    new sparcdb::LogicalType(sparcdb::UnionType::GetMemberType(logical_type, index)));
}

char *sparcdb_struct_type_child_name(sparcdb_logical_type type, idx_t index) {
	if (!AssertInternalType(type, sparcdb::PhysicalType::STRUCT)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return strdup(sparcdb::StructType::GetChildName(logical_type, index).c_str());
}

char *sparcdb_logical_type_get_alias(sparcdb_logical_type type) {
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	return logical_type.HasAlias() ? strdup(logical_type.GetAlias().c_str()) : nullptr;
}

void sparcdb_logical_type_set_alias(sparcdb_logical_type type, const char *alias) {
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	logical_type.SetAlias(alias);
}

sparcdb_logical_type sparcdb_struct_type_child_type(sparcdb_logical_type type, idx_t index) {
	if (!AssertInternalType(type, sparcdb::PhysicalType::STRUCT)) {
		return nullptr;
	}
	auto &logical_type = *(reinterpret_cast<sparcdb::LogicalType *>(type));
	if (logical_type.InternalType() != sparcdb::PhysicalType::STRUCT) {
		return nullptr;
	}
	return reinterpret_cast<sparcdb_logical_type>(
	    new sparcdb::LogicalType(sparcdb::StructType::GetChildType(logical_type, index)));
}

sparcdb_state sparcdb_register_logical_type(sparcdb_connection connection, sparcdb_logical_type type,
                                          sparcdb_create_type_info info) {
	if (!connection || !type) {
		return SparcDBError;
	}

	// Unused for now
	(void)info;

	const auto &base_type = *reinterpret_cast<sparcdb::LogicalType *>(type);
	if (!base_type.HasAlias()) {
		return SparcDBError;
	}

	if (sparcdb::TypeVisitor::Contains(base_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(base_type, sparcdb::LogicalTypeId::ANY)) {
		return SparcDBError;
	}

	try {
		const auto con = reinterpret_cast<sparcdb::Connection *>(connection);
		con->context->RunFunctionInTransaction([&]() {
			auto &catalog = sparcdb::Catalog::GetSystemCatalog(*con->context);
			sparcdb::CreateTypeInfo info(base_type.GetAlias(), base_type);
			info.temporary = true;
			info.internal = true;
			catalog.CreateType(*con->context, info);
		});
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBSuccess;
}
