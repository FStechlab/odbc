
#ifndef WIDECHAR_HPP
#define WIDECHAR_HPP

#pragma once

#include "sparcdb_odbc.hpp"

namespace sparcdb {
namespace widechar {

SPARCDB_API std::vector<SQLCHAR> utf16_to_utf8_lenient(const SQLWCHAR *in_buf, std::size_t in_buf_len,
                                           const SQLWCHAR **first_invalid_char = nullptr);

SPARCDB_API std::vector<SQLWCHAR> utf8_to_utf16_lenient(const SQLCHAR *in_buf, std::size_t in_buf_len,
                                                       const SQLCHAR **first_invalid_char = nullptr);

SPARCDB_API std::size_t utf16_length(const SQLWCHAR *buf);

SPARCDB_API std::vector<SQLCHAR> utf8_alloc_out_vec(SQLSMALLINT utf16_len);

SPARCDB_API void utf16_write_str(SQLRETURN ret, const std::vector<SQLCHAR> &utf8_vec, SQLWCHAR *utf16_str_out,
                                SQLLEN buffer_len_chars, SQLSMALLINT *len_out_chars);

SPARCDB_API void utf16_write_str(SQLRETURN ret, const std::vector<SQLCHAR> &utf8_vec, SQLWCHAR *utf16_str_out,
                                SQLLEN buffer_len_chars, SQLINTEGER *len_out_chars);


struct utf16_conv {
public:
  SQLWCHAR *utf16_str = 0;
  std::size_t utf16_len = 0;
  std::vector<SQLCHAR> utf8_vec;
  SQLCHAR *utf8_str = 0;

  SPARCDB_API utf16_conv(SQLWCHAR *utf16_str, SQLLEN utf16_str_len);
  SPARCDB_API utf16_conv(const utf16_conv &) = delete;
  SPARCDB_API utf16_conv(utf16_conv &&other);

  SPARCDB_API utf16_conv &operator=(const utf16_conv &) = delete;
  SPARCDB_API utf16_conv &operator=(utf16_conv &&other);
  
  SPARCDB_API std::size_t utf8_len();
  SPARCDB_API SQLSMALLINT utf8_len_smallint();
  SPARCDB_API SQLINTEGER utf8_len_int();
  SPARCDB_API std::string to_utf8_str();
};

} // namespace widechar
} // namespace sparcdb

#endif // WIDECHAR_HPP 