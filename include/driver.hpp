#ifndef DRIVER_HPP
#define DRIVER_HPP

#include "sparcdb_odbc.hpp"

namespace sparcdb {

SQLRETURN FreeHandle(SQLSMALLINT handle_type, SQLHANDLE handle);

} // namespace sparcdb

#endif
