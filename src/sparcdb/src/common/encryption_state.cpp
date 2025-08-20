#include "sparcdb/common/encryption_state.hpp"

namespace sparcdb {

EncryptionState::EncryptionState(const std::string *key) {
	// abstract class, no implementation needed
}

EncryptionState::~EncryptionState() {
}

void EncryptionState::InitializeEncryption(sparcdb::const_data_ptr_t iv, sparcdb::idx_t iv_len, const std::string *key) {
	throw NotImplementedException("EncryptionState Abstract Class is called");
}

void EncryptionState::InitializeDecryption(sparcdb::const_data_ptr_t iv, sparcdb::idx_t iv_len, const std::string *key) {
	throw NotImplementedException("EncryptionState Abstract Class is called");
}

size_t EncryptionState::Process(sparcdb::const_data_ptr_t in, sparcdb::idx_t in_len, sparcdb::data_ptr_t out,
                                sparcdb::idx_t out_len) {
	throw NotImplementedException("EncryptionState Abstract Class is called");
}

size_t EncryptionState::Finalize(sparcdb::data_ptr_t out, sparcdb::idx_t out_len, sparcdb::data_ptr_t tag,
                                 sparcdb::idx_t tag_len) {
	throw NotImplementedException("EncryptionState Abstract Class is called");
}

void EncryptionState::GenerateRandomData(sparcdb::data_ptr_t data, sparcdb::idx_t len) {
	throw NotImplementedException("EncryptionState Abstract Class is called");
}

} // namespace sparcdb
