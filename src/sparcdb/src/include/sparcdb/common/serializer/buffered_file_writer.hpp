//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/serializer/buffered_file_writer.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/serializer/write_stream.hpp"
#include "sparcdb/common/file_system.hpp"

namespace sparcdb {

#define FILE_BUFFER_SIZE 4096

class BufferedFileWriter : public WriteStream {
public:
	static constexpr FileOpenFlags DEFAULT_OPEN_FLAGS = FileFlags::FILE_FLAGS_WRITE | FileFlags::FILE_FLAGS_FILE_CREATE;

	//! Serializes to a buffer allocated by the serializer, will expand when
	//! writing past the initial threshold
	SPARCDB_API BufferedFileWriter(FileSystem &fs, const string &path, FileOpenFlags open_flags = DEFAULT_OPEN_FLAGS);

	FileSystem &fs;
	string path;
	unsafe_unique_array<data_t> data;
	idx_t offset;
	idx_t total_written;
	unique_ptr<FileHandle> handle;

public:
	SPARCDB_API void WriteData(const_data_ptr_t buffer, idx_t write_size) override;
	//! Flush all changes to the file and then close the file
	SPARCDB_API void Close();
	//! Flush all changes and fsync the file to disk
	SPARCDB_API void Sync();
	//! Flush the buffer to the file (without sync)
	SPARCDB_API void Flush();
	//! Returns the current size of the file
	SPARCDB_API idx_t GetFileSize();
	//! Truncate the size to a previous size (given that size <= GetFileSize())
	SPARCDB_API void Truncate(idx_t size);

	SPARCDB_API idx_t GetTotalWritten() const;
};

} // namespace sparcdb
