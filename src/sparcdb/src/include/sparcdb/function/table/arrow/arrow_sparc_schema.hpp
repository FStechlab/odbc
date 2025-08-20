//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/table/arrow/arrow_sparc_schema.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/types/validity_mask.hpp"

#include "sparcdb/common/types.hpp"
#include "sparcdb/common/unordered_map.hpp"
#include "sparcdb/common/unique_ptr.hpp"
#include "sparcdb/function/table/arrow/arrow_type_info.hpp"
#include "sparcdb/common/arrow/arrow.hpp"

namespace sparcdb {
struct DBConfig;

struct ArrowArrayScanState;

typedef void (*cast_arrow_sparc_t)(ClientContext &context, Vector &source, Vector &result, idx_t count);

typedef void (*cast_sparc_arrow_t)(ClientContext &context, Vector &source, Vector &result, idx_t count);

class ArrowTypeExtensionData {
public:
	explicit ArrowTypeExtensionData(const LogicalType &sparcdb_type, const LogicalType &internal_type_p,
	                                cast_arrow_sparc_t arrow_to_sparcdb = nullptr,
	                                cast_sparc_arrow_t sparcdb_to_arrow = nullptr)
	    : arrow_to_sparcdb(arrow_to_sparcdb), sparcdb_to_arrow(sparcdb_to_arrow), sparcdb_type(sparcdb_type),
	      internal_type(internal_type_p) {
	}

	explicit ArrowTypeExtensionData(const LogicalType &sparcdb_type)
	    : sparcdb_type(sparcdb_type), internal_type(sparcdb_type) {
	}

	//! (Optional) Callback to function that converts an Arrow Array to a SparcDB Vector
	cast_arrow_sparc_t arrow_to_sparcdb = nullptr;
	//! (Optional) Callback to function that converts a SparcDB Vector to an Arrow Array
	cast_sparc_arrow_t sparcdb_to_arrow = nullptr;

	LogicalType GetInternalType() const;

	//! This function returns possible extension types to given SparcDB types
	static unordered_map<idx_t, const shared_ptr<ArrowTypeExtensionData>>
	GetExtensionTypes(ClientContext &context, const vector<LogicalType> &sparcdb_types);
	LogicalType GetSparcDBType() const;

private:
	//! Original SparcDB Type (e.g., UHUGEINT)
	LogicalType sparcdb_type;
	//! Internal type is a type that refers to the produced sparcdb vector when consuming the arrow format
	LogicalType internal_type;
};

class ArrowType {
public:
	//! From a SparcDB type
	explicit ArrowType(LogicalType type_p, unique_ptr<ArrowTypeInfo> type_info = nullptr)
	    : type(std::move(type_p)), type_info(std::move(type_info)) {
	}
	explicit ArrowType(string error_message_p, bool not_implemented_p = false)
	    : type(LogicalTypeId::INVALID), type_info(nullptr), error_message(std::move(error_message_p)),
	      not_implemented(not_implemented_p) {
	}

public:
	LogicalType GetSparcType(bool use_dictionary = false) const;

	void SetDictionary(unique_ptr<ArrowType> dictionary);
	bool HasDictionary() const;
	const ArrowType &GetDictionary() const;

	bool RunEndEncoded() const;
	void SetRunEndEncoded();

	template <class T>
	const T &GetTypeInfo() const {
		return type_info->Cast<T>();
	}
	void ThrowIfInvalid() const;

	static unique_ptr<ArrowType> GetTypeFromFormat(string &format);
	static unique_ptr<ArrowType> GetTypeFromFormat(DBConfig &config, ArrowSchema &schema, string &format);

	static unique_ptr<ArrowType> GetTypeFromSchema(DBConfig &config, ArrowSchema &schema);

	static unique_ptr<ArrowType> CreateListType(DBConfig &config, ArrowSchema &child, ArrowVariableSizeType size_type,
	                                            bool view);

	static unique_ptr<ArrowType> GetArrowLogicalType(DBConfig &config, ArrowSchema &schema);

	bool HasExtension() const;

	//! The Arrow Type Extension data, if any
	shared_ptr<ArrowTypeExtensionData> extension_data;

protected:
	LogicalType type;
	//! Hold the optional type if the array is a dictionary
	unique_ptr<ArrowType> dictionary_type;
	//! Is run-end-encoded
	bool run_end_encoded = false;
	unique_ptr<ArrowTypeInfo> type_info;
	//! Error message in case of an invalid type (i.e., from an unsupported extension)
	string error_message;
	//! In case of an error do we throw not implemented?
	bool not_implemented = false;
};

using arrow_column_map_t = unordered_map<idx_t, shared_ptr<ArrowType>>;

struct ArrowTableType {
public:
	void AddColumn(idx_t index, shared_ptr<ArrowType> type);
	const arrow_column_map_t &GetColumns() const;

private:
	arrow_column_map_t arrow_convert_data;
};

} // namespace sparcdb
