#include "sparcdb/common/types/data_chunk.hpp"
#include "sparcdb/common/types/string_type.hpp"
#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/type_visitor.hpp"

#include <string.h>

sparcdb_data_chunk sparcdb_create_data_chunk(sparcdb_logical_type *column_types, idx_t column_count) {
	if (!column_types) {
		return nullptr;
	}
	sparcdb::vector<sparcdb::LogicalType> types;
	for (idx_t i = 0; i < column_count; i++) {
		auto logical_type = reinterpret_cast<sparcdb::LogicalType *>(column_types[i]);
		if (sparcdb::TypeVisitor::Contains(*logical_type, sparcdb::LogicalTypeId::INVALID) ||
		    sparcdb::TypeVisitor::Contains(*logical_type, sparcdb::LogicalTypeId::ANY)) {
			return nullptr;
		}
		types.push_back(*logical_type);
	}

	auto result = new sparcdb::DataChunk();
	try {
		result->Initialize(sparcdb::Allocator::DefaultAllocator(), types);
	} catch (...) {
		delete result;
		return nullptr;
	}

	return reinterpret_cast<sparcdb_data_chunk>(result);
}

void sparcdb_destroy_data_chunk(sparcdb_data_chunk *chunk) {
	if (chunk && *chunk) {
		auto data_chunk = reinterpret_cast<sparcdb::DataChunk *>(*chunk);
		delete data_chunk;
		*chunk = nullptr;
	}
}

void sparcdb_data_chunk_reset(sparcdb_data_chunk chunk) {
	if (!chunk) {
		return;
	}
	auto dchunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	dchunk->Reset();
}

sparcdb_vector sparcdb_create_vector(sparcdb_logical_type type, idx_t capacity) {
	auto dtype = reinterpret_cast<sparcdb::LogicalType *>(type);
	auto vector = new sparcdb::Vector(*dtype, capacity);
	return reinterpret_cast<sparcdb_vector>(vector);
}

void sparcdb_destroy_vector(sparcdb_vector *vector) {
	if (vector && *vector) {
		auto dvector = reinterpret_cast<sparcdb::Vector *>(*vector);
		delete dvector;
		*vector = nullptr;
	}
}

idx_t sparcdb_data_chunk_get_column_count(sparcdb_data_chunk chunk) {
	if (!chunk) {
		return 0;
	}
	auto dchunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	return dchunk->ColumnCount();
}

sparcdb_vector sparcdb_data_chunk_get_vector(sparcdb_data_chunk chunk, idx_t col_idx) {
	if (!chunk || col_idx >= sparcdb_data_chunk_get_column_count(chunk)) {
		return nullptr;
	}
	auto dchunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	return reinterpret_cast<sparcdb_vector>(&dchunk->data[col_idx]);
}

idx_t sparcdb_data_chunk_get_size(sparcdb_data_chunk chunk) {
	if (!chunk) {
		return 0;
	}
	auto dchunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	return dchunk->size();
}

void sparcdb_data_chunk_set_size(sparcdb_data_chunk chunk, idx_t size) {
	if (!chunk) {
		return;
	}
	auto dchunk = reinterpret_cast<sparcdb::DataChunk *>(chunk);
	dchunk->SetCardinality(size);
}

sparcdb_logical_type sparcdb_vector_get_column_type(sparcdb_vector vector) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(v->GetType()));
}

void *sparcdb_vector_get_data(sparcdb_vector vector) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return sparcdb::FlatVector::GetData(*v);
}

uint64_t *sparcdb_vector_get_validity(sparcdb_vector vector) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	switch (v->GetVectorType()) {
	case sparcdb::VectorType::CONSTANT_VECTOR:
		return sparcdb::ConstantVector::Validity(*v).GetData();
	case sparcdb::VectorType::FLAT_VECTOR:
		return sparcdb::FlatVector::Validity(*v).GetData();
	default:
		return nullptr;
	}
}

void sparcdb_vector_ensure_validity_writable(sparcdb_vector vector) {
	if (!vector) {
		return;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	auto &validity = sparcdb::FlatVector::Validity(*v);
	validity.EnsureWritable();
}

void sparcdb_vector_assign_string_element(sparcdb_vector vector, idx_t index, const char *str) {
	sparcdb_vector_assign_string_element_len(vector, index, str, strlen(str));
}

void sparcdb_vector_assign_string_element_len(sparcdb_vector vector, idx_t index, const char *str, idx_t str_len) {
	if (!vector) {
		return;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	auto data = sparcdb::FlatVector::GetData<sparcdb::string_t>(*v);
	data[index] = sparcdb::StringVector::AddStringOrBlob(*v, str, str_len);
}

sparcdb_vector sparcdb_list_vector_get_child(sparcdb_vector vector) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return reinterpret_cast<sparcdb_vector>(&sparcdb::ListVector::GetEntry(*v));
}

idx_t sparcdb_list_vector_get_size(sparcdb_vector vector) {
	if (!vector) {
		return 0;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return sparcdb::ListVector::GetListSize(*v);
}

sparcdb_state sparcdb_list_vector_set_size(sparcdb_vector vector, idx_t size) {
	if (!vector) {
		return sparcdb_state::SparcDBError;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	sparcdb::ListVector::SetListSize(*v, size);
	return sparcdb_state::SparcDBSuccess;
}

sparcdb_state sparcdb_list_vector_reserve(sparcdb_vector vector, idx_t required_capacity) {
	if (!vector) {
		return sparcdb_state::SparcDBError;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	sparcdb::ListVector::Reserve(*v, required_capacity);
	return sparcdb_state::SparcDBSuccess;
}

sparcdb_vector sparcdb_struct_vector_get_child(sparcdb_vector vector, idx_t index) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return reinterpret_cast<sparcdb_vector>(sparcdb::StructVector::GetEntries(*v)[index].get());
}

sparcdb_vector sparcdb_array_vector_get_child(sparcdb_vector vector) {
	if (!vector) {
		return nullptr;
	}
	auto v = reinterpret_cast<sparcdb::Vector *>(vector);
	return reinterpret_cast<sparcdb_vector>(&sparcdb::ArrayVector::GetEntry(*v));
}

bool sparcdb_validity_row_is_valid(uint64_t *validity, idx_t row) {
	if (!validity) {
		return true;
	}
	idx_t entry_idx = row / 64;
	idx_t idx_in_entry = row % 64;
	return validity[entry_idx] & ((idx_t)1 << idx_in_entry);
}

void sparcdb_validity_set_row_validity(uint64_t *validity, idx_t row, bool valid) {
	if (valid) {
		sparcdb_validity_set_row_valid(validity, row);
	} else {
		sparcdb_validity_set_row_invalid(validity, row);
	}
}

void sparcdb_validity_set_row_invalid(uint64_t *validity, idx_t row) {
	if (!validity) {
		return;
	}
	idx_t entry_idx = row / 64;
	idx_t idx_in_entry = row % 64;
	validity[entry_idx] &= ~((uint64_t)1 << idx_in_entry);
}

void sparcdb_validity_set_row_valid(uint64_t *validity, idx_t row) {
	if (!validity) {
		return;
	}
	idx_t entry_idx = row / 64;
	idx_t idx_in_entry = row % 64;
	validity[entry_idx] |= (uint64_t)1 << idx_in_entry;
}

sparcdb_selection_vector sparcdb_create_selection_vector(idx_t size) {
	return reinterpret_cast<sparcdb_selection_vector>(new sparcdb::SelectionVector(size));
}

void sparcdb_destroy_selection_vector(sparcdb_selection_vector vector) {
	delete reinterpret_cast<sparcdb::SelectionVector *>(vector);
}

sel_t *sparcdb_selection_vector_get_data_ptr(sparcdb_selection_vector vector) {
	return reinterpret_cast<sparcdb::SelectionVector *>(vector)->data();
}

void sparcdb_slice_vector(sparcdb_vector dict, sparcdb_selection_vector selection, idx_t len) {
	auto ddict = reinterpret_cast<sparcdb::Vector *>(dict);
	auto dselection = reinterpret_cast<sparcdb::SelectionVector *>(selection);
	ddict->Slice(*dselection, len);
}

void sparcdb_vector_reference_value(sparcdb_vector vector, sparcdb_value value) {
	auto dvector = reinterpret_cast<sparcdb::Vector *>(vector);
	auto dvalue = reinterpret_cast<sparcdb::Value *>(value);
	dvector->Reference(*dvalue);
}

void sparcdb_vector_reference_vector(sparcdb_vector to_vector, sparcdb_vector from_vector) {
	auto dto_vector = reinterpret_cast<sparcdb::Vector *>(to_vector);
	auto dfrom_vector = reinterpret_cast<sparcdb::Vector *>(from_vector);
	dto_vector->Reference(*dfrom_vector);
}
