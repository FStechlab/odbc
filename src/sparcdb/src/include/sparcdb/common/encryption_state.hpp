//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/encryption_state.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/helper.hpp"
#include "sparcdb/common/types/value.hpp"

namespace sparcdb {

class EncryptionState {

public:
	SPARCDB_API explicit EncryptionState(const std::string *key = nullptr);
	SPARCDB_API virtual ~EncryptionState();

public:
	SPARCDB_API virtual void InitializeEncryption(const_data_ptr_t iv, idx_t iv_len, const std::string *key);
	SPARCDB_API virtual void InitializeDecryption(const_data_ptr_t iv, idx_t iv_len, const std::string *key);
	SPARCDB_API virtual size_t Process(const_data_ptr_t in, idx_t in_len, data_ptr_t out, idx_t out_len);
	SPARCDB_API virtual size_t Finalize(data_ptr_t out, idx_t out_len, data_ptr_t tag, idx_t tag_len);
	SPARCDB_API virtual void GenerateRandomData(data_ptr_t data, idx_t len);

public:
	enum Mode { ENCRYPT, DECRYPT };
	enum Cipher { GCM, CTR };
};

class EncryptionUtil {

public:
	SPARCDB_API explicit EncryptionUtil() {};

public:
	virtual shared_ptr<EncryptionState> CreateEncryptionState(const std::string *key = nullptr) const {
		return make_shared_ptr<EncryptionState>();
	}

	virtual ~EncryptionUtil() {
	}
};

} // namespace sparcdb
