//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/likely.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#if __GNUC__
#define SPARCDB_BUILTIN_EXPECT(cond, expected_value) (__builtin_expect(cond, expected_value))
#else
#define SPARCDB_BUILTIN_EXPECT(cond, expected_value) (cond)
#endif

#define SPARCDB_LIKELY(...)   SPARCDB_BUILTIN_EXPECT((__VA_ARGS__), 1)
#define SPARCDB_UNLIKELY(...) SPARCDB_BUILTIN_EXPECT((__VA_ARGS__), 0)
