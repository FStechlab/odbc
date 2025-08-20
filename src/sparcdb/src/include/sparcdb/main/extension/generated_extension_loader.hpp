//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/extension/generated_extension_loader.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/string.hpp"
#include "sparcdb/common/vector.hpp"
#include "sparcdb/main/database.hpp"

#if defined(GENERATED_EXTENSION_HEADERS) && !defined(SPARCDB_AMALGAMATION)
#include "sparcdb/common/common.hpp"
#include "generated_extension_headers.hpp"

namespace sparcdb {

//! Looks through the CMake-generated list of extensions that are linked into SparcDB currently to try load <extension>
bool TryLoadLinkedExtension(SparcDB &db, const string &extension);

vector<string> LinkedExtensions();
vector<string> LoadedExtensionTestPaths();

} // namespace sparcdb
#endif
