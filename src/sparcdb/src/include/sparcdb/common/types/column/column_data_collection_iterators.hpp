//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/types/column/column_data_collection_iterators.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/types/column/column_data_scan_states.hpp"

namespace sparcdb {
class ColumnDataCollection;

class ColumnDataChunkIterationHelper {
public:
	SPARCDB_API ColumnDataChunkIterationHelper(const ColumnDataCollection &collection, vector<column_t> column_ids);

private:
	const ColumnDataCollection &collection;
	vector<column_t> column_ids;

private:
	class ColumnDataChunkIterator;

	class ColumnDataChunkIterator {
	public:
		SPARCDB_API explicit ColumnDataChunkIterator(const ColumnDataCollection *collection_p,
		                                            vector<column_t> column_ids);

		const ColumnDataCollection *collection;
		ColumnDataScanState scan_state;
		shared_ptr<DataChunk> scan_chunk;
		idx_t row_index;

	public:
		SPARCDB_API void Next();

		SPARCDB_API ColumnDataChunkIterator &operator++();
		SPARCDB_API bool operator!=(const ColumnDataChunkIterator &other) const;
		SPARCDB_API DataChunk &operator*() const;
	};

public:
	ColumnDataChunkIterator begin() { // NOLINT: match stl API
		return ColumnDataChunkIterator(&collection, column_ids);
	}
	ColumnDataChunkIterator end() { // NOLINT: match stl API
		return ColumnDataChunkIterator(nullptr, vector<column_t>());
	}
};

class ColumnDataRowIterationHelper {
public:
	SPARCDB_API explicit ColumnDataRowIterationHelper(const ColumnDataCollection &collection);

private:
	const ColumnDataCollection &collection;

private:
	class ColumnDataRowIterator;

	class ColumnDataRowIterator {
	public:
		SPARCDB_API explicit ColumnDataRowIterator(const ColumnDataCollection *collection_p);

		const ColumnDataCollection *collection;
		ColumnDataScanState scan_state;
		shared_ptr<DataChunk> scan_chunk;
		ColumnDataRow current_row;

	public:
		void Next();

		SPARCDB_API ColumnDataRowIterator &operator++();
		SPARCDB_API bool operator!=(const ColumnDataRowIterator &other) const;
		SPARCDB_API const ColumnDataRow &operator*() const;
	};

public:
	SPARCDB_API ColumnDataRowIterator begin(); // NOLINT: match stl API
	SPARCDB_API ColumnDataRowIterator end();   // NOLINT: match stl API
};

} // namespace sparcdb
