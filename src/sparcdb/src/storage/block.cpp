#include "sparcdb/storage/block.hpp"
#include "sparcdb/common/optional_idx.hpp"
#include "sparcdb/common/assert.hpp"

namespace sparcdb {

Block::Block(Allocator &allocator, const block_id_t id, const idx_t block_size, const idx_t block_header_size)
    : FileBuffer(allocator, FileBufferType::BLOCK, block_size, block_header_size), id(id) {
}

Block::Block(Allocator &allocator, block_id_t id, uint32_t internal_size, idx_t block_header_size)
    : FileBuffer(allocator, FileBufferType::BLOCK, internal_size, block_header_size), id(id) {
	D_ASSERT((AllocSize() & (Storage::SECTOR_SIZE - 1)) == 0);
}

Block::Block(Allocator &allocator, block_id_t id, BlockManager &block_manager)
    : FileBuffer(allocator, FileBufferType::BLOCK, block_manager), id(id) {
	D_ASSERT((AllocSize() & (Storage::SECTOR_SIZE - 1)) == 0);
}

Block::Block(FileBuffer &source, block_id_t id) : FileBuffer(source, FileBufferType::BLOCK), id(id) {
	D_ASSERT((AllocSize() & (Storage::SECTOR_SIZE - 1)) == 0);
}

} // namespace sparcdb
