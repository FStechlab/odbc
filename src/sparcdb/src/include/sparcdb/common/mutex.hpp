//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/mutex.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#ifdef __MVS__
#include <time.h>
#endif
#include <mutex>

namespace sparcdb {
using std::lock_guard;
using std::mutex;
using std::unique_lock;
} // namespace sparcdb
