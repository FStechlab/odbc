#include "sparcdb/catalog/catalog_entry/copy_function_catalog_entry.hpp"
#include "sparcdb/parser/parsed_data/create_copy_function_info.hpp"

namespace sparcdb {

CopyFunctionCatalogEntry::CopyFunctionCatalogEntry(Catalog &catalog, SchemaCatalogEntry &schema,
                                                   CreateCopyFunctionInfo &info)
    : StandardEntry(CatalogType::COPY_FUNCTION_ENTRY, schema, catalog, info.name), function(info.function) {
}

} // namespace sparcdb
