//===----------------------------------------------------------------------===//
//                         SparcDB
//
// mbedtls_wrapper.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/optional_ptr.hpp"
#include "sparcdb/common/typedefs.hpp"
#include "sparcdb/common/encryption_state.hpp"

#include <string>

typedef struct mbedtls_cipher_context_t mbedtls_cipher_context_t;
typedef struct mbedtls_cipher_info_t mbedtls_cipher_info_t;

namespace sparcdb_mbedtls {

class MbedTlsWrapper {
public:
	static void ComputeSha256Hash(const char *in, size_t in_len, char *out);
	static std::string ComputeSha256Hash(const std::string &file_content);
	static bool IsValidSha256Signature(const std::string &pubkey, const std::string &signature,
	                                   const std::string &sha256_hash);
	static void Hmac256(const char *key, size_t key_len, const char *message, size_t message_len, char *out);
	static void ToBase16(char *in, char *out, size_t len);

	static constexpr size_t SHA256_HASH_LENGTH_BYTES = 32;
	static constexpr size_t SHA256_HASH_LENGTH_TEXT = 64;

	class SHA256State {
	public:
		SHA256State();
		~SHA256State();
		void AddString(const std::string &str);
		std::string Finalize();
		void FinishHex(char *out);

	private:
		void *sha_context;
	};

	static constexpr size_t SHA1_HASH_LENGTH_BYTES = 20;
	static constexpr size_t SHA1_HASH_LENGTH_TEXT = 40;

	class SHA1State {
	public:
		SHA1State();
		~SHA1State();
		void AddString(const std::string &str);
		std::string Finalize();
		void FinishHex(char *out);

	private:
		void *sha_context;
	};

class AESStateMBEDTLS : public sparcdb::EncryptionState {
	public:
		SPARCDB_API explicit AESStateMBEDTLS(const std::string *key = nullptr);
		SPARCDB_API ~AESStateMBEDTLS() override;

	public:
		SPARCDB_API void InitializeEncryption(sparcdb::const_data_ptr_t iv, sparcdb::idx_t iv_len, const std::string *key) override;
		SPARCDB_API void InitializeDecryption(sparcdb::const_data_ptr_t iv, sparcdb::idx_t iv_len, const std::string *key) override;
		SPARCDB_API size_t Process(sparcdb::const_data_ptr_t in, sparcdb::idx_t in_len, sparcdb::data_ptr_t out,
		                          sparcdb::idx_t out_len) override;
		SPARCDB_API size_t Finalize(sparcdb::data_ptr_t out, sparcdb::idx_t out_len, sparcdb::data_ptr_t tag, sparcdb::idx_t tag_len) override;

		SPARCDB_API static void GenerateRandomDataStatic(sparcdb::data_ptr_t data, sparcdb::idx_t len);
		SPARCDB_API void GenerateRandomData(sparcdb::data_ptr_t data, sparcdb::idx_t len) override;
		SPARCDB_API void FinalizeGCM(sparcdb::data_ptr_t tag, sparcdb::idx_t tag_len);
		SPARCDB_API const mbedtls_cipher_info_t *GetCipher(size_t key_len);

	private:
		Mode mode;
		Cipher cipher = GCM;
		sparcdb::unique_ptr<mbedtls_cipher_context_t> context;
	};

	class AESStateMBEDTLSFactory : public sparcdb::EncryptionUtil {

	public:
		sparcdb::shared_ptr<sparcdb::EncryptionState> CreateEncryptionState(const std::string *key = nullptr) const override {
			return sparcdb::make_shared_ptr<MbedTlsWrapper::AESStateMBEDTLS>(key);
		}

		~AESStateMBEDTLSFactory() override {} //
	};
};

} // namespace sparcdb_mbedtls
