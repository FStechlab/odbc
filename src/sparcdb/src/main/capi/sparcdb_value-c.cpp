#include "sparcdb/common/hugeint.hpp"
#include "sparcdb/common/type_visitor.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/types/null_value.hpp"
#include "sparcdb/common/types/string_type.hpp"
#include "sparcdb/common/types/uuid.hpp"
#include "sparcdb/common/types/value.hpp"
#include "sparcdb/common/types/varint.hpp"
#include "sparcdb/main/capi/capi_internal.hpp"

using sparcdb::LogicalTypeId;

static sparcdb_value WrapValue(sparcdb::Value *value) {
	return reinterpret_cast<sparcdb_value>(value);
}

static sparcdb::LogicalType &UnwrapType(sparcdb_logical_type type) {
	return *(reinterpret_cast<sparcdb::LogicalType *>(type));
}

static sparcdb::Value &UnwrapValue(sparcdb_value value) {
	return *(reinterpret_cast<sparcdb::Value *>(value));
}
void sparcdb_destroy_value(sparcdb_value *value) {
	if (value && *value) {
		auto &unwrap_value = UnwrapValue(*value);
		delete &unwrap_value;
		*value = nullptr;
	}
}

sparcdb_value sparcdb_create_varchar_length(const char *text, idx_t length) {
	return WrapValue(new sparcdb::Value(std::string(text, length)));
}

sparcdb_value sparcdb_create_varchar(const char *text) {
	return sparcdb_create_varchar_length(text, strlen(text));
}

template <class T>
static sparcdb_value CAPICreateValue(T input) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::CreateValue<T>(input)));
}

template <class T, LogicalTypeId TYPE_ID>
static T CAPIGetValue(sparcdb_value val) {
	auto &v = UnwrapValue(val);
	if (!v.DefaultTryCastAs(TYPE_ID)) {
		return sparcdb::NullValue<T>();
	}
	return v.GetValue<T>();
}

sparcdb_value sparcdb_create_bool(bool input) {
	return CAPICreateValue(input);
}
bool sparcdb_get_bool(sparcdb_value val) {
	return CAPIGetValue<bool, LogicalTypeId::BOOLEAN>(val);
}
sparcdb_value sparcdb_create_int8(int8_t input) {
	return CAPICreateValue(input);
}
int8_t sparcdb_get_int8(sparcdb_value val) {
	return CAPIGetValue<int8_t, LogicalTypeId::TINYINT>(val);
}
sparcdb_value sparcdb_create_uint8(uint8_t input) {
	return CAPICreateValue(input);
}
uint8_t sparcdb_get_uint8(sparcdb_value val) {
	return CAPIGetValue<uint8_t, LogicalTypeId::UTINYINT>(val);
}
sparcdb_value sparcdb_create_int16(int16_t input) {
	return CAPICreateValue(input);
}
int16_t sparcdb_get_int16(sparcdb_value val) {
	return CAPIGetValue<int16_t, LogicalTypeId::SMALLINT>(val);
}
sparcdb_value sparcdb_create_uint16(uint16_t input) {
	return CAPICreateValue(input);
}
uint16_t sparcdb_get_uint16(sparcdb_value val) {
	return CAPIGetValue<uint16_t, LogicalTypeId::USMALLINT>(val);
}
sparcdb_value sparcdb_create_int32(int32_t input) {
	return CAPICreateValue(input);
}
int32_t sparcdb_get_int32(sparcdb_value val) {
	return CAPIGetValue<int32_t, LogicalTypeId::INTEGER>(val);
}
sparcdb_value sparcdb_create_uint32(uint32_t input) {
	return CAPICreateValue(input);
}
uint32_t sparcdb_get_uint32(sparcdb_value val) {
	return CAPIGetValue<uint32_t, LogicalTypeId::UINTEGER>(val);
}
sparcdb_value sparcdb_create_uint64(uint64_t input) {
	return CAPICreateValue(input);
}
uint64_t sparcdb_get_uint64(sparcdb_value val) {
	return CAPIGetValue<uint64_t, LogicalTypeId::UBIGINT>(val);
}
sparcdb_value sparcdb_create_int64(int64_t input) {
	return CAPICreateValue(input);
}
int64_t sparcdb_get_int64(sparcdb_value val) {
	return CAPIGetValue<int64_t, LogicalTypeId::BIGINT>(val);
}
sparcdb_value sparcdb_create_hugeint(sparcdb_hugeint input) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::HUGEINT(sparcdb::hugeint_t(input.upper, input.lower))));
}
sparcdb_hugeint sparcdb_get_hugeint(sparcdb_value val) {
	auto res = CAPIGetValue<sparcdb::hugeint_t, LogicalTypeId::HUGEINT>(val);
	return {res.lower, res.upper};
}
sparcdb_value sparcdb_create_uhugeint(sparcdb_uhugeint input) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::UHUGEINT(sparcdb::uhugeint_t(input.upper, input.lower))));
}
sparcdb_uhugeint sparcdb_get_uhugeint(sparcdb_value val) {
	auto res = CAPIGetValue<sparcdb::uhugeint_t, LogicalTypeId::UHUGEINT>(val);
	return {res.lower, res.upper};
}
sparcdb_value sparcdb_create_varint(sparcdb_varint input) {
	return WrapValue(new sparcdb::Value(
	    sparcdb::Value::VARINT(sparcdb::Varint::FromByteArray(input.data, input.size, input.is_negative))));
}
sparcdb_varint sparcdb_get_varint(sparcdb_value val) {
	auto v = UnwrapValue(val).DefaultCastAs(sparcdb::LogicalType::VARINT);
	auto &str = sparcdb::StringValue::Get(v);
	sparcdb::vector<uint8_t> byte_array;
	bool is_negative;
	sparcdb::Varint::GetByteArray(byte_array, is_negative, sparcdb::string_t(str));
	auto size = byte_array.size();
	auto data = reinterpret_cast<uint8_t *>(malloc(size));
	memcpy(data, byte_array.data(), size);
	return {data, size, is_negative};
}
sparcdb_value sparcdb_create_decimal(sparcdb_decimal input) {
	sparcdb::hugeint_t hugeint(input.value.upper, input.value.lower);
	int64_t int64;
	if (sparcdb::Hugeint::TryCast<int64_t>(hugeint, int64)) {
		// The int64 DECIMAL value constructor will select the appropriate physical type based on width.
		return WrapValue(new sparcdb::Value(sparcdb::Value::DECIMAL(int64, input.width, input.scale)));
	} else {
		// The hugeint DECIMAL value constructor always uses a physical hugeint, and requires width >= MAX_WIDTH_INT64.
		return WrapValue(new sparcdb::Value(sparcdb::Value::DECIMAL(hugeint, input.width, input.scale)));
	}
}
sparcdb_decimal sparcdb_get_decimal(sparcdb_value val) {
	auto &v = UnwrapValue(val);
	auto &type = v.type();
	if (type.id() != LogicalTypeId::DECIMAL) {
		return {0, 0, {0, 0}};
	}
	auto width = sparcdb::DecimalType::GetWidth(type);
	auto scale = sparcdb::DecimalType::GetScale(type);
	sparcdb::hugeint_t hugeint = sparcdb::IntegralValue::Get(v);
	return {width, scale, {hugeint.lower, hugeint.upper}};
}
sparcdb_value sparcdb_create_float(float input) {
	return CAPICreateValue(input);
}
float sparcdb_get_float(sparcdb_value val) {
	return CAPIGetValue<float, LogicalTypeId::FLOAT>(val);
}
sparcdb_value sparcdb_create_double(double input) {
	return CAPICreateValue(input);
}
double sparcdb_get_double(sparcdb_value val) {
	return CAPIGetValue<double, LogicalTypeId::DOUBLE>(val);
}
sparcdb_value sparcdb_create_date(sparcdb_date input) {
	return CAPICreateValue(sparcdb::date_t(input.days));
}
sparcdb_date sparcdb_get_date(sparcdb_value val) {
	return {CAPIGetValue<sparcdb::date_t, LogicalTypeId::DATE>(val).days};
}
sparcdb_value sparcdb_create_time(sparcdb_time input) {
	return CAPICreateValue(sparcdb::dtime_t(input.micros));
}
sparcdb_time sparcdb_get_time(sparcdb_value val) {
	return {CAPIGetValue<sparcdb::dtime_t, LogicalTypeId::TIME>(val).micros};
}
sparcdb_value sparcdb_create_time_tz_value(sparcdb_time_tz input) {
	return CAPICreateValue(sparcdb::dtime_tz_t(input.bits));
}
sparcdb_time_tz sparcdb_get_time_tz(sparcdb_value val) {
	return {CAPIGetValue<sparcdb::dtime_tz_t, LogicalTypeId::TIME_TZ>(val).bits};
}

sparcdb_value sparcdb_create_timestamp(sparcdb_timestamp input) {
	sparcdb::timestamp_t ts(input.micros);
	return CAPICreateValue(ts);
}

sparcdb_timestamp sparcdb_get_timestamp(sparcdb_value val) {
	if (!val) {
		return {0};
	}
	return {CAPIGetValue<sparcdb::timestamp_t, LogicalTypeId::TIMESTAMP>(val).value};
}

sparcdb_value sparcdb_create_timestamp_tz(sparcdb_timestamp input) {
	sparcdb::timestamp_tz_t ts(input.micros);
	return CAPICreateValue(ts);
}

sparcdb_timestamp sparcdb_get_timestamp_tz(sparcdb_value val) {
	if (!val) {
		return {0};
	}
	return {CAPIGetValue<sparcdb::timestamp_tz_t, LogicalTypeId::TIMESTAMP_TZ>(val).value};
}

sparcdb_value sparcdb_create_timestamp_s(sparcdb_timestamp_s input) {
	sparcdb::timestamp_sec_t ts(input.seconds);
	return CAPICreateValue(ts);
}

sparcdb_timestamp_s sparcdb_get_timestamp_s(sparcdb_value val) {
	if (!val) {
		return {0};
	}
	return {CAPIGetValue<sparcdb::timestamp_sec_t, LogicalTypeId::TIMESTAMP_SEC>(val).value};
}

sparcdb_value sparcdb_create_timestamp_ms(sparcdb_timestamp_ms input) {
	sparcdb::timestamp_ms_t ts(input.millis);
	return CAPICreateValue(ts);
}

sparcdb_timestamp_ms sparcdb_get_timestamp_ms(sparcdb_value val) {
	if (!val) {
		return {0};
	}
	return {CAPIGetValue<sparcdb::timestamp_ms_t, LogicalTypeId::TIMESTAMP_MS>(val).value};
}

sparcdb_value sparcdb_create_timestamp_ns(sparcdb_timestamp_ns input) {
	sparcdb::timestamp_ns_t ts(input.nanos);
	return CAPICreateValue(ts);
}

sparcdb_timestamp_ns sparcdb_get_timestamp_ns(sparcdb_value val) {
	if (!val) {
		return {0};
	}
	return {CAPIGetValue<sparcdb::timestamp_ns_t, LogicalTypeId::TIMESTAMP_NS>(val).value};
}

sparcdb_value sparcdb_create_interval(sparcdb_interval input) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::INTERVAL(input.months, input.days, input.micros)));
}
sparcdb_interval sparcdb_get_interval(sparcdb_value val) {
	auto interval = CAPIGetValue<sparcdb::interval_t, LogicalTypeId::INTERVAL>(val);
	return {interval.months, interval.days, interval.micros};
}
sparcdb_value sparcdb_create_blob(const uint8_t *data, idx_t length) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::BLOB((const uint8_t *)data, length)));
}
sparcdb_blob sparcdb_get_blob(sparcdb_value val) {
	auto res = UnwrapValue(val).DefaultCastAs(sparcdb::LogicalType::BLOB);
	auto &str = sparcdb::StringValue::Get(res);

	auto result = reinterpret_cast<void *>(malloc(sizeof(char) * str.size()));
	memcpy(result, str.c_str(), str.size());
	return {result, str.size()};
}
sparcdb_value sparcdb_create_bit(sparcdb_bit input) {
	return WrapValue(new sparcdb::Value(sparcdb::Value::BIT(input.data, input.size)));
}
sparcdb_bit sparcdb_get_bit(sparcdb_value val) {
	auto v = UnwrapValue(val).DefaultCastAs(sparcdb::LogicalType::BIT);
	auto &str = sparcdb::StringValue::Get(v);
	auto size = str.size();
	auto data = reinterpret_cast<uint8_t *>(malloc(size));
	memcpy(data, str.c_str(), size);
	return {data, size};
}
sparcdb_value sparcdb_create_uuid(sparcdb_uhugeint input) {
	// uhugeint_t has a constexpr ctor with upper first
	return WrapValue(new sparcdb::Value(sparcdb::Value::UUID(sparcdb::UUID::FromUHugeint({input.upper, input.lower}))));
}
sparcdb_uhugeint sparcdb_get_uuid(sparcdb_value val) {
	auto hugeint = CAPIGetValue<sparcdb::hugeint_t, LogicalTypeId::UUID>(val);
	auto uhugeint = sparcdb::UUID::ToUHugeint(hugeint);
	// sparcdb_uhugeint has no constexpr ctor; struct is lower first
	return {uhugeint.lower, uhugeint.upper};
}

sparcdb_logical_type sparcdb_get_value_type(sparcdb_value val) {
	auto &type = UnwrapValue(val).type();
	return (sparcdb_logical_type)(&type);
}

char *sparcdb_get_varchar(sparcdb_value value) {
	auto val = reinterpret_cast<sparcdb::Value *>(value);
	auto str_val = val->DefaultCastAs(sparcdb::LogicalType::VARCHAR);
	auto &str = sparcdb::StringValue::Get(str_val);

	auto result = reinterpret_cast<char *>(malloc(sizeof(char) * (str.size() + 1)));
	memcpy(result, str.c_str(), str.size());
	result[str.size()] = '\0';
	return result;
}
sparcdb_value sparcdb_create_struct_value(sparcdb_logical_type type, sparcdb_value *values) {
	if (!type || !values) {
		return nullptr;
	}
	const auto &logical_type = UnwrapType(type);
	if (logical_type.id() != sparcdb::LogicalTypeId::STRUCT) {
		return nullptr;
	}
	if (sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::ANY)) {
		return nullptr;
	}

	auto count = sparcdb::StructType::GetChildCount(logical_type);
	sparcdb::vector<sparcdb::Value> unwrapped_values;
	for (idx_t i = 0; i < count; i++) {
		auto value = values[i];
		if (!value) {
			return nullptr;
		}
		unwrapped_values.emplace_back(UnwrapValue(value));
	}
	sparcdb::Value *struct_value = new sparcdb::Value;
	try {
		*struct_value = sparcdb::Value::STRUCT(logical_type, std::move(unwrapped_values));
	} catch (...) {
		delete struct_value;
		return nullptr;
	}
	return WrapValue(struct_value);
}

sparcdb_value sparcdb_create_list_value(sparcdb_logical_type type, sparcdb_value *values, idx_t value_count) {
	if (!type || !values) {
		return nullptr;
	}
	auto &logical_type = UnwrapType(type);
	sparcdb::vector<sparcdb::Value> unwrapped_values;
	if (sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::ANY)) {
		return nullptr;
	}

	for (idx_t i = 0; i < value_count; i++) {
		auto value = values[i];
		if (!value) {
			return nullptr;
		}
		unwrapped_values.push_back(UnwrapValue(value));
	}
	sparcdb::Value *list_value = new sparcdb::Value;
	try {
		*list_value = sparcdb::Value::LIST(logical_type, std::move(unwrapped_values));
	} catch (...) {
		delete list_value;
		return nullptr;
	}
	return WrapValue(list_value);
}

sparcdb_value sparcdb_create_array_value(sparcdb_logical_type type, sparcdb_value *values, idx_t value_count) {
	if (!type || !values) {
		return nullptr;
	}
	if (value_count >= sparcdb::ArrayType::MAX_ARRAY_SIZE) {
		return nullptr;
	}
	auto &logical_type = UnwrapType(type);
	if (sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(logical_type, sparcdb::LogicalTypeId::ANY)) {
		return nullptr;
	}
	sparcdb::vector<sparcdb::Value> unwrapped_values;

	for (idx_t i = 0; i < value_count; i++) {
		auto value = values[i];
		if (!value) {
			return nullptr;
		}
		unwrapped_values.push_back(UnwrapValue(value));
	}
	sparcdb::Value *array_value = new sparcdb::Value;
	try {
		*array_value = sparcdb::Value::ARRAY(logical_type, std::move(unwrapped_values));
	} catch (...) {
		delete array_value;
		return nullptr;
	}
	return WrapValue(array_value);
}

sparcdb_value sparcdb_create_map_value(sparcdb_logical_type map_type, sparcdb_value *keys, sparcdb_value *values,
                                     idx_t entry_count) {
	if (!map_type || !keys || !values) {
		return nullptr;
	}
	const auto &map_logical_type = UnwrapType(map_type);
	if (map_logical_type.id() != sparcdb::LogicalTypeId::MAP) {
		return nullptr;
	}
	if (sparcdb::TypeVisitor::Contains(map_logical_type, sparcdb::LogicalTypeId::INVALID) ||
	    sparcdb::TypeVisitor::Contains(map_logical_type, sparcdb::LogicalTypeId::ANY)) {
		return nullptr;
	}

	const auto &key_logical_type = sparcdb::MapType::KeyType(map_logical_type);
	const auto &value_logical_type = sparcdb::MapType::ValueType(map_logical_type);
	sparcdb::vector<sparcdb::Value> unwrapped_keys;
	sparcdb::vector<sparcdb::Value> unwrapped_values;
	for (idx_t i = 0; i < entry_count; i++) {
		const auto key = keys[i];
		const auto value = values[i];
		if (!key || !value) {
			return nullptr;
		}
		unwrapped_keys.emplace_back(UnwrapValue(key));
		unwrapped_values.emplace_back(UnwrapValue(value));
	}
	sparcdb::Value *map_value = new sparcdb::Value;
	try {
		*map_value = sparcdb::Value::MAP(key_logical_type, value_logical_type, std::move(unwrapped_keys),
		                                std::move(unwrapped_values));
	} catch (...) {
		delete map_value;
		return nullptr;
	}
	return WrapValue(map_value);
}

sparcdb_value sparcdb_create_union_value(sparcdb_logical_type union_type, idx_t tag_index, sparcdb_value value) {
	if (!union_type || !value) {
		return nullptr;
	}
	const auto &union_logical_type = UnwrapType(union_type);
	if (union_logical_type.id() != sparcdb::LogicalTypeId::UNION) {
		return nullptr;
	}
	idx_t member_count = sparcdb::UnionType::GetMemberCount(union_logical_type);
	if (tag_index >= member_count) {
		return nullptr;
	}
	const auto &member_type = sparcdb::UnionType::GetMemberType(union_logical_type, tag_index);
	const auto &unwrapped_value = UnwrapValue(value);
	if (unwrapped_value.type() != member_type) {
		return nullptr;
	}
	const auto member_types = sparcdb::UnionType::CopyMemberTypes(union_logical_type);
	sparcdb::Value *union_value = new sparcdb::Value;
	try {
		*union_value = sparcdb::Value::UNION(member_types, sparcdb::NumericCast<uint8_t>(tag_index), unwrapped_value);
	} catch (...) {
		delete union_value;
		return nullptr;
	}
	return WrapValue(union_value);
}

idx_t sparcdb_get_map_size(sparcdb_value value) {
	if (!value) {
		return 0;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::MAP || val.IsNull()) {
		return 0;
	}

	auto &children = sparcdb::MapValue::GetChildren(val);
	return children.size();
}

sparcdb_value sparcdb_get_map_key(sparcdb_value value, idx_t index) {
	if (!value) {
		return nullptr;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::MAP || val.IsNull()) {
		return nullptr;
	}

	auto &children = sparcdb::MapValue::GetChildren(val);
	if (index >= children.size()) {
		return nullptr;
	}

	auto &child = children[index];
	auto &child_struct = sparcdb::StructValue::GetChildren(child);
	return WrapValue(new sparcdb::Value(child_struct[0]));
}

sparcdb_value sparcdb_get_map_value(sparcdb_value value, idx_t index) {
	if (!value) {
		return nullptr;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::MAP || val.IsNull()) {
		return nullptr;
	}

	auto &children = sparcdb::MapValue::GetChildren(val);
	if (index >= children.size()) {
		return nullptr;
	}

	auto &child = children[index];
	auto &child_struct = sparcdb::StructValue::GetChildren(child);
	return WrapValue(new sparcdb::Value(child_struct[1]));
}

bool sparcdb_is_null_value(sparcdb_value value) {
	if (!value) {
		return false;
	}
	return UnwrapValue(value).IsNull();
}

sparcdb_value sparcdb_create_null_value() {
	return WrapValue(new sparcdb::Value());
}

idx_t sparcdb_get_list_size(sparcdb_value value) {
	if (!value) {
		return 0;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::LIST || val.IsNull()) {
		return 0;
	}

	auto &children = sparcdb::ListValue::GetChildren(val);
	return children.size();
}

sparcdb_value sparcdb_get_list_child(sparcdb_value value, idx_t index) {
	if (!value) {
		return nullptr;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::LIST || val.IsNull()) {
		return nullptr;
	}

	auto &children = sparcdb::ListValue::GetChildren(val);
	if (index >= children.size()) {
		return nullptr;
	}

	return WrapValue(new sparcdb::Value(children[index]));
}

sparcdb_value sparcdb_create_enum_value(sparcdb_logical_type type, uint64_t value) {
	if (!type) {
		return nullptr;
	}

	auto &logical_type = UnwrapType(type);
	if (logical_type.id() != LogicalTypeId::ENUM) {
		return nullptr;
	}

	if (value >= sparcdb::EnumType::GetSize(logical_type)) {
		return nullptr;
	}

	return WrapValue(new sparcdb::Value(sparcdb::Value::ENUM(value, logical_type)));
}

uint64_t sparcdb_get_enum_value(sparcdb_value value) {
	if (!value) {
		return 0;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::ENUM || val.IsNull()) {
		return 0;
	}

	return val.GetValue<uint64_t>();
}

sparcdb_value sparcdb_get_struct_child(sparcdb_value value, idx_t index) {
	if (!value) {
		return nullptr;
	}

	auto val = UnwrapValue(value);
	if (val.type().id() != LogicalTypeId::STRUCT || val.IsNull()) {
		return nullptr;
	}

	auto &children = sparcdb::StructValue::GetChildren(val);
	if (index >= children.size()) {
		return nullptr;
	}

	return WrapValue(new sparcdb::Value(children[index]));
}

char *sparcdb_value_to_string(sparcdb_value val) {
	if (!val) {
		return nullptr;
	}

	auto v = UnwrapValue(val);
	auto str = v.ToSQLString();

	auto result = reinterpret_cast<char *>(malloc(sizeof(char) * (str.size() + 1)));
	memcpy(result, str.c_str(), str.size());
	result[str.size()] = '\0';
	return result;
}
