//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/compressed_file_system.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/file_system.hpp"

namespace sparcdb {
class CompressedFile;

struct StreamData {
	// various buffers & pointers
	bool write = false;
	bool refresh = false;
	unsafe_unique_array<data_t> in_buff;
	unsafe_unique_array<data_t> out_buff;
	data_ptr_t out_buff_start = nullptr;
	data_ptr_t out_buff_end = nullptr;
	data_ptr_t in_buff_start = nullptr;
	data_ptr_t in_buff_end = nullptr;

	idx_t in_buf_size = 0;
	idx_t out_buf_size = 0;
};

struct StreamWrapper {
	SPARCDB_API virtual ~StreamWrapper();

	SPARCDB_API virtual void Initialize(CompressedFile &file, bool write) = 0;
	SPARCDB_API virtual bool Read(StreamData &stream_data) = 0;
	SPARCDB_API virtual void Write(CompressedFile &file, StreamData &stream_data, data_ptr_t buffer,
	                              int64_t nr_bytes) = 0;
	SPARCDB_API virtual void Close() = 0;
};

class CompressedFileSystem : public FileSystem {
public:
	SPARCDB_API int64_t Read(FileHandle &handle, void *buffer, int64_t nr_bytes) override;
	SPARCDB_API int64_t Write(FileHandle &handle, void *buffer, int64_t nr_bytes) override;

	SPARCDB_API void Reset(FileHandle &handle) override;

	SPARCDB_API int64_t GetFileSize(FileHandle &handle) override;

	SPARCDB_API bool OnDiskFile(FileHandle &handle) override;
	SPARCDB_API bool CanSeek() override;

	SPARCDB_API virtual unique_ptr<StreamWrapper> CreateStream() = 0;
	SPARCDB_API virtual idx_t InBufferSize() = 0;
	SPARCDB_API virtual idx_t OutBufferSize() = 0;
};

class CompressedFile : public FileHandle {
public:
	SPARCDB_API CompressedFile(CompressedFileSystem &fs, unique_ptr<FileHandle> child_handle_p, const string &path);
	SPARCDB_API ~CompressedFile() override;

	SPARCDB_API idx_t GetProgress() override;

	CompressedFileSystem &compressed_fs;
	unique_ptr<FileHandle> child_handle;
	//! Whether the file is opened for reading or for writing
	bool write = false;
	StreamData stream_data;

public:
	SPARCDB_API void Initialize(bool write);
	SPARCDB_API int64_t ReadData(void *buffer, int64_t nr_bytes);
	SPARCDB_API int64_t WriteData(data_ptr_t buffer, int64_t nr_bytes);
	SPARCDB_API void Close() override;

private:
	idx_t current_position = 0;
	unique_ptr<StreamWrapper> stream_wrapper;
};

} // namespace sparcdb
