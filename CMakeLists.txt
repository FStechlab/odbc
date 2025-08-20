cmake_minimum_required(VERSION 3.12.0)

project(datasparc-odbc-jdbc-bridge)
find_package(ODBC)
find_package(Threads REQUIRED)
find_package(JNI REQUIRED)

set(CMAKE_CXX_STANDARD "11" CACHE STRING "C++ standard to enforce")
set(CMAKE_VERBOSE_MAKEFILE OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT ODBC_FOUND)
  message(FATAL_ERROR "No ODBC found; you need to install unixodbc-dev.")
endif()

if(NOT JNI_FOUND)
  message(FATAL_ERROR "No JNI found; you need to install JDK.")
endif()

message(STATUS "JNI include directories: ${JNI_INCLUDE_DIRS}")
message(STATUS "JNI libraries: ${JNI_LIBRARIES}")

# Try to find JNI headers manually if not found
if(NOT JNI_INCLUDE_DIRS)
  find_path(JNI_INCLUDE_DIRS jni.h
    PATHS
    $ENV{JAVA_HOME}/include
    $ENV{JAVA_HOME}/include/win32
    "C:/Program Files/Java/*/include"
    "C:/Program Files/Java/*/include/win32"
    "C:/Program Files (x86)/Java/*/include"
    "C:/Program Files (x86)/Java/*/include/win32"
    DOC "JNI include directory"
  )
  if(JNI_INCLUDE_DIRS)
    message(STATUS "Found JNI headers manually: ${JNI_INCLUDE_DIRS}")
  else()
    message(WARNING "Could not find JNI headers automatically")
  endif()
endif()

# JDBC Driver configuration (always enable JDBC driver build path)
set(JDBC_DRIVER_JAR "${CMAKE_CURRENT_SOURCE_DIR}/dbhawk-jdbc-6.6.3-jar-with-dependencies.jar")
add_definitions(-DJDBC_DRIVER_AVAILABLE)
set(JDBC_DRIVER_AVAILABLE TRUE)
message(STATUS "Forcing JDBC driver path enabled (JDBC_DRIVER_AVAILABLE=TRUE). JAR will be provided at runtime: ${JDBC_DRIVER_JAR}")

set(LINK_LIB_LIST "")

if(WIN32)
  list(APPEND LINK_LIB_LIST dbghelp)
endif()

if(ODBC_FOUND)
  message(STATUS "ODBC library found at: " ${ODBC_LIBRARIES})
  get_filename_component(ODBC_LIB_DIR ${ODBC_LIBRARIES} DIRECTORY)
  message(STATUS "ODBC library path: " ${ODBC_LIB_DIR})
  find_library(ODBCINST_LIB NAMES odbcinst libodbcinst HINTS ${ODBC_LIB_DIR})
  if(ODBCINST_LIB)
    list(APPEND LINK_LIB_LIST ${ODBCINST_LIB})
    add_definitions(-DODBC_LINK_ODBCINST)
    message(STATUS "Found ODBCINST_LIB: " ${ODBCINST_LIB})
  endif()

  if(WIN32)
    file(READ src/sparcdb/src/function/table/version/pragma_version.cpp PRAGMA_VERSION_CPP_TEXT)
    string(REGEX MATCH "^.*#define[ \t]+SPARCDB_VERSION[ \t]+\"v([0-9]+)\.([0-9]+)\.([0-9]+).*$" _ ${PRAGMA_VERSION_CPP_TEXT})
    set(SPARCDB_ENGINE_VERSION ${CMAKE_MATCH_1}${CMAKE_MATCH_2}${CMAKE_MATCH_3})
    message(STATUS "Version number parsed out from pragma_version.cpp: ${SPARCDB_ENGINE_VERSION}")
    set(SPARCDB_ODBC_VERSION "00")
    set(SPARCDB_WIN_COMMA_VERSiON "${SPARCDB_ENGINE_VERSION},${SPARCDB_ODBC_VERSION},00,00")
    set(SPARCDB_WIN_DOT_VERSiON "${SPARCDB_ENGINE_VERSION}.${SPARCDB_ODBC_VERSION}.00.00")
    configure_file(${CMAKE_CURRENT_LIST_DIR}/sparcdb_odbc.rc.in ${CMAKE_CURRENT_BINARY_DIR}/datasparc_odbc_jdbc_bridge.rc)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin)
    add_subdirectory(winsetup)
    list(APPEND LINK_LIB_LIST $<$<PLATFORM_ID:Windows>:odbccp32>)
    list(APPEND LINK_LIB_LIST
         $<$<PLATFORM_ID:Windows>:legacy_stdio_definitions>)
  endif()
endif()

set(SPARCDB_SYSTEM_LIBS ${CMAKE_DL_LIBS})
if(MSVC)
  set(SPARCDB_SYSTEM_LIBS ${SPARCDB_SYSTEM_LIBS} ws2_32 rstrtmgr bcrypt)
endif()

if(OSX_BUILD_UNIVERSAL)
  SET(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures for Mac OS X" FORCE)
endif()

add_definitions(-DSPARCDB_BUILD_LIBRARY -DNO_FRAMEWORKS -DSPARCDB_EXTENSION_CORE_FUNCTIONS_LINKED -DSPARCDB_EXTENSION_PARQUET_LINKED -DSPARCDB_EXTENSION_ICU_LINKED -DSPARCDB_EXTENSION_JSON_LINKED)

include_directories(src/sparcdb/src/include/ src/sparcdb/src/include src/sparcdb/third_party/concurrentqueue src/sparcdb/third_party/fast_float src/sparcdb/third_party/fastpforlib src/sparcdb/third_party/fmt/include src/sparcdb/third_party/fsst src/sparcdb/third_party/httplib src/sparcdb/third_party/hyperloglog src/sparcdb/third_party/jaro_winkler src/sparcdb/third_party/jaro_winkler/details src/sparcdb/third_party/libpg_query src/sparcdb/third_party/libpg_query/include src/sparcdb/third_party/lz4 src/sparcdb/third_party/brotli/include src/sparcdb/third_party/brotli/common src/sparcdb/third_party/brotli/dec src/sparcdb/third_party/brotli/enc src/sparcdb/third_party/mbedtls/include src/sparcdb/third_party/mbedtls/library src/sparcdb/third_party/miniz src/sparcdb/third_party/pcg src/sparcdb/third_party/re2 src/sparcdb/third_party/skiplist src/sparcdb/third_party/tdigest src/sparcdb/third_party/utf8proc src/sparcdb/third_party/utf8proc/include src/sparcdb/third_party/yyjson/include src/sparcdb/third_party/zstd/include src/sparcdb/extension/core_functions/include src/sparcdb/extension/parquet/include src/sparcdb/third_party/parquet src/sparcdb/third_party/thrift src/sparcdb/third_party/lz4 src/sparcdb/third_party/brotli/include src/sparcdb/third_party/brotli/common src/sparcdb/third_party/brotli/dec src/sparcdb/third_party/brotli/enc src/sparcdb/third_party/snappy src/sparcdb/third_party/mbedtls src/sparcdb/third_party/mbedtls/include src/sparcdb/third_party/zstd/include src/sparcdb/extension/icu/include src/sparcdb/extension/icu/third_party/icu/common src/sparcdb/extension/icu/third_party/icu/i18n src/sparcdb/extension/json/include ${ODBC_INCLUDE_DIRS} ${JNI_INCLUDE_DIRS} include third_party)

add_subdirectory(src)

set(CORE_OBJECT_FILES src/sparcdb/ub_src_catalog.cpp src/sparcdb/ub_src_catalog_catalog_entry.cpp src/sparcdb/ub_src_catalog_catalog_entry_dependency.cpp src/sparcdb/ub_src_catalog_default.cpp src/sparcdb/ub_src_common_adbc.cpp src/sparcdb/ub_src_common_adbc_nanoarrow.cpp src/sparcdb/ub_src_common.cpp src/sparcdb/ub_src_common_arrow_appender.cpp src/sparcdb/ub_src_common_arrow.cpp src/sparcdb/ub_src_common_crypto.cpp src/sparcdb/ub_src_common_enums.cpp src/sparcdb/ub_src_common_exception.cpp src/sparcdb/ub_src_common_multi_file.cpp src/sparcdb/ub_src_common_operator.cpp src/sparcdb/ub_src_common_progress_bar.cpp src/sparcdb/ub_src_common_row_operations.cpp src/sparcdb/ub_src_common_serializer.cpp src/sparcdb/ub_src_common_sort.cpp src/sparcdb/ub_src_common_tree_renderer.cpp src/sparcdb/ub_src_common_types.cpp src/sparcdb/ub_src_common_types_column.cpp src/sparcdb/ub_src_common_types_row.cpp src/sparcdb/ub_src_common_value_operations.cpp src/sparcdb/src/common/vector_operations/boolean_operators.cpp src/sparcdb/src/common/vector_operations/comparison_operators.cpp src/sparcdb/src/common/vector_operations/generators.cpp src/sparcdb/src/common/vector_operations/is_distinct_from.cpp src/sparcdb/src/common/vector_operations/null_operations.cpp src/sparcdb/src/common/vector_operations/numeric_inplace_operators.cpp src/sparcdb/src/common/vector_operations/vector_cast.cpp src/sparcdb/src/common/vector_operations/vector_copy.cpp src/sparcdb/src/common/vector_operations/vector_hash.cpp src/sparcdb/src/common/vector_operations/vector_storage.cpp src/sparcdb/ub_src_execution.cpp src/sparcdb/ub_src_execution_expression_executor.cpp src/sparcdb/ub_src_execution_index_art.cpp src/sparcdb/ub_src_execution_index.cpp src/sparcdb/ub_src_execution_nested_loop_join.cpp src/sparcdb/ub_src_execution_operator_aggregate.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_buffer_manager.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_encode.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_scanner.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_sniffer.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_state_machine.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_table_function.cpp src/sparcdb/ub_src_execution_operator_csv_scanner_util.cpp src/sparcdb/ub_src_execution_operator_filter.cpp src/sparcdb/ub_src_execution_operator_helper.cpp src/sparcdb/ub_src_execution_operator_join.cpp src/sparcdb/ub_src_execution_operator_order.cpp src/sparcdb/ub_src_execution_operator_persistent.cpp src/sparcdb/ub_src_execution_operator_projection.cpp src/sparcdb/ub_src_execution_operator_scan.cpp src/sparcdb/ub_src_execution_operator_schema.cpp src/sparcdb/ub_src_execution_operator_set.cpp src/sparcdb/ub_src_execution_physical_plan.cpp src/sparcdb/ub_src_execution_sample.cpp src/sparcdb/ub_src_function_aggregate_distributive.cpp src/sparcdb/ub_src_function_aggregate.cpp src/sparcdb/ub_src_function.cpp src/sparcdb/ub_src_function_cast.cpp src/sparcdb/ub_src_function_cast_union.cpp src/sparcdb/ub_src_function_pragma.cpp src/sparcdb/ub_src_function_scalar_compressed_materialization.cpp src/sparcdb/ub_src_function_scalar.cpp src/sparcdb/ub_src_function_scalar_date.cpp src/sparcdb/ub_src_function_scalar_generic.cpp src/sparcdb/ub_src_function_scalar_list.cpp src/sparcdb/ub_src_function_scalar_map.cpp src/sparcdb/ub_src_function_scalar_operator.cpp src/sparcdb/ub_src_function_scalar_sequence.cpp src/sparcdb/ub_src_function_scalar_string.cpp src/sparcdb/ub_src_function_scalar_string_regexp.cpp src/sparcdb/ub_src_function_scalar_struct.cpp src/sparcdb/ub_src_function_scalar_system.cpp src/sparcdb/ub_src_function_table_arrow.cpp src/sparcdb/ub_src_function_table.cpp src/sparcdb/ub_src_function_table_system.cpp src/sparcdb/ub_src_function_table_version.cpp src/sparcdb/ub_src_function_window.cpp src/sparcdb/ub_src_logging.cpp src/sparcdb/ub_src_main.cpp src/sparcdb/ub_src_main_buffered_data.cpp src/sparcdb/ub_src_main_capi.cpp src/sparcdb/ub_src_main_capi_cast.cpp src/sparcdb/ub_src_main_chunk_scan_state.cpp src/sparcdb/src/main/extension/extension_alias.cpp src/sparcdb/src/main/extension/extension_helper.cpp src/sparcdb/src/main/extension/extension_install.cpp src/sparcdb/src/main/extension/extension_load.cpp src/sparcdb/src/main/extension/extension_util.cpp src/sparcdb/ub_src_main_http.cpp src/sparcdb/ub_src_main_relation.cpp src/sparcdb/ub_src_main_secret.cpp src/sparcdb/ub_src_main_settings.cpp src/sparcdb/ub_src_optimizer.cpp src/sparcdb/ub_src_optimizer_compressed_materialization.cpp src/sparcdb/ub_src_optimizer_join_order.cpp src/sparcdb/ub_src_optimizer_matcher.cpp src/sparcdb/ub_src_optimizer_pullup.cpp src/sparcdb/ub_src_optimizer_pushdown.cpp src/sparcdb/ub_src_optimizer_rule.cpp src/sparcdb/ub_src_optimizer_statistics_expression.cpp src/sparcdb/ub_src_optimizer_statistics_operator.cpp src/sparcdb/ub_src_parallel.cpp src/sparcdb/ub_src_parser.cpp src/sparcdb/ub_src_parser_constraints.cpp src/sparcdb/ub_src_parser_expression.cpp src/sparcdb/ub_src_parser_parsed_data.cpp src/sparcdb/ub_src_parser_query_node.cpp src/sparcdb/ub_src_parser_statement.cpp src/sparcdb/ub_src_parser_tableref.cpp src/sparcdb/ub_src_parser_transform_constraint.cpp src/sparcdb/ub_src_parser_transform_expression.cpp src/sparcdb/ub_src_parser_transform_helpers.cpp src/sparcdb/ub_src_parser_transform_statement.cpp src/sparcdb/ub_src_parser_transform_tableref.cpp src/sparcdb/ub_src_planner.cpp src/sparcdb/ub_src_planner_binder_expression.cpp src/sparcdb/ub_src_planner_binder_query_node.cpp src/sparcdb/ub_src_planner_binder_statement.cpp src/sparcdb/ub_src_planner_binder_tableref.cpp src/sparcdb/ub_src_planner_expression.cpp src/sparcdb/ub_src_planner_expression_binder.cpp src/sparcdb/ub_src_planner_filter.cpp src/sparcdb/ub_src_planner_operator.cpp src/sparcdb/ub_src_planner_subquery.cpp src/sparcdb/ub_src_storage.cpp src/sparcdb/ub_src_storage_buffer.cpp src/sparcdb/ub_src_storage_checkpoint.cpp src/sparcdb/ub_src_storage_compression_alp.cpp src/sparcdb/ub_src_storage_compression.cpp src/sparcdb/ub_src_storage_compression_chimp.cpp src/sparcdb/ub_src_storage_compression_dict_fsst.cpp src/sparcdb/ub_src_storage_compression_dictionary.cpp src/sparcdb/ub_src_storage_compression_roaring.cpp src/sparcdb/ub_src_storage_metadata.cpp src/sparcdb/ub_src_storage_serialization.cpp src/sparcdb/ub_src_storage_statistics.cpp src/sparcdb/ub_src_storage_table.cpp src/sparcdb/ub_src_transaction.cpp src/sparcdb/src/verification/copied_statement_verifier.cpp src/sparcdb/src/verification/deserialized_statement_verifier.cpp src/sparcdb/src/verification/external_statement_verifier.cpp src/sparcdb/src/verification/fetch_row_verifier.cpp src/sparcdb/src/verification/no_operator_caching_verifier.cpp src/sparcdb/src/verification/parsed_statement_verifier.cpp src/sparcdb/src/verification/prepared_statement_verifier.cpp src/sparcdb/src/verification/statement_verifier.cpp src/sparcdb/src/verification/unoptimized_statement_verifier.cpp src/sparcdb/third_party/fmt/format.cc src/sparcdb/third_party/fsst/libfsst.cpp src/sparcdb/third_party/miniz/miniz.cpp src/sparcdb/third_party/re2/re2/bitmap256.cc src/sparcdb/third_party/re2/re2/bitstate.cc src/sparcdb/third_party/re2/re2/compile.cc src/sparcdb/third_party/re2/re2/dfa.cc src/sparcdb/third_party/re2/re2/filtered_re2.cc src/sparcdb/third_party/re2/re2/mimics_pcre.cc src/sparcdb/third_party/re2/re2/nfa.cc src/sparcdb/third_party/re2/re2/onepass.cc src/sparcdb/third_party/re2/re2/parse.cc src/sparcdb/third_party/re2/re2/perl_groups.cc src/sparcdb/third_party/re2/re2/prefilter.cc src/sparcdb/third_party/re2/re2/prefilter_tree.cc src/sparcdb/third_party/re2/re2/prog.cc src/sparcdb/third_party/re2/re2/re2.cc src/sparcdb/third_party/re2/re2/regexp.cc src/sparcdb/third_party/re2/re2/set.cc src/sparcdb/third_party/re2/re2/simplify.cc src/sparcdb/third_party/re2/re2/stringpiece.cc src/sparcdb/third_party/re2/re2/tostring.cc src/sparcdb/third_party/re2/re2/unicode_casefold.cc src/sparcdb/third_party/re2/re2/unicode_groups.cc src/sparcdb/third_party/re2/util/rune.cc src/sparcdb/third_party/re2/util/strutil.cc src/sparcdb/third_party/hyperloglog/hyperloglog.cpp src/sparcdb/third_party/hyperloglog/sds.cpp src/sparcdb/third_party/skiplist/SkipList.cpp src/sparcdb/third_party/fastpforlib/bitpacking.cpp src/sparcdb/third_party/utf8proc/utf8proc.cpp src/sparcdb/third_party/utf8proc/utf8proc_wrapper.cpp src/sparcdb/third_party/libpg_query/pg_functions.cpp src/sparcdb/third_party/libpg_query/postgres_parser.cpp src/sparcdb/third_party/libpg_query/src_backend_nodes_list.cpp src/sparcdb/third_party/libpg_query/src_backend_nodes_makefuncs.cpp src/sparcdb/third_party/libpg_query/src_backend_nodes_value.cpp src/sparcdb/third_party/libpg_query/src_backend_parser_gram.cpp src/sparcdb/third_party/libpg_query/src_backend_parser_parser.cpp src/sparcdb/third_party/libpg_query/src_backend_parser_scan.cpp src/sparcdb/third_party/libpg_query/src_backend_parser_scansup.cpp src/sparcdb/third_party/libpg_query/src_common_keywords.cpp src/sparcdb/third_party/mbedtls/library/aes.cpp src/sparcdb/third_party/mbedtls/library/asn1parse.cpp src/sparcdb/third_party/mbedtls/library/asn1write.cpp src/sparcdb/third_party/mbedtls/library/base64.cpp src/sparcdb/third_party/mbedtls/library/bignum.cpp src/sparcdb/third_party/mbedtls/library/bignum_core.cpp src/sparcdb/third_party/mbedtls/library/cipher.cpp src/sparcdb/third_party/mbedtls/library/cipher_wrap.cpp src/sparcdb/third_party/mbedtls/library/constant_time.cpp src/sparcdb/third_party/mbedtls/library/gcm.cpp src/sparcdb/third_party/mbedtls/library/md.cpp src/sparcdb/third_party/mbedtls/library/oid.cpp src/sparcdb/third_party/mbedtls/library/pem.cpp src/sparcdb/third_party/mbedtls/library/pk.cpp src/sparcdb/third_party/mbedtls/library/pk_wrap.cpp src/sparcdb/third_party/mbedtls/library/pkparse.cpp src/sparcdb/third_party/mbedtls/library/platform.cpp src/sparcdb/third_party/mbedtls/library/platform_util.cpp src/sparcdb/third_party/mbedtls/library/rsa.cpp src/sparcdb/third_party/mbedtls/library/rsa_alt_helpers.cpp src/sparcdb/third_party/mbedtls/library/sha1.cpp src/sparcdb/third_party/mbedtls/library/sha256.cpp src/sparcdb/third_party/mbedtls/mbedtls_wrapper.cpp src/sparcdb/third_party/yyjson/yyjson.cpp src/sparcdb/third_party/zstd/common/debug.cpp src/sparcdb/third_party/zstd/common/entropy_common.cpp src/sparcdb/third_party/zstd/common/error_private.cpp src/sparcdb/third_party/zstd/common/fse_decompress.cpp src/sparcdb/third_party/zstd/common/pool.cpp src/sparcdb/third_party/zstd/common/threading.cpp src/sparcdb/third_party/zstd/common/xxhash.cpp src/sparcdb/third_party/zstd/common/zstd_common.cpp src/sparcdb/third_party/zstd/compress/fse_compress.cpp src/sparcdb/third_party/zstd/compress/hist.cpp src/sparcdb/third_party/zstd/compress/huf_compress.cpp src/sparcdb/third_party/zstd/compress/zstd_compress.cpp src/sparcdb/third_party/zstd/compress/zstd_compress_literals.cpp src/sparcdb/third_party/zstd/compress/zstd_compress_sequences.cpp src/sparcdb/third_party/zstd/compress/zstd_compress_superblock.cpp src/sparcdb/third_party/zstd/compress/zstd_double_fast.cpp src/sparcdb/third_party/zstd/compress/zstd_fast.cpp src/sparcdb/third_party/zstd/compress/zstd_lazy.cpp src/sparcdb/third_party/zstd/compress/zstd_ldm.cpp src/sparcdb/third_party/zstd/compress/zstd_opt.cpp src/sparcdb/third_party/zstd/compress/zstdmt_compress.cpp src/sparcdb/third_party/zstd/decompress/huf_decompress.cpp src/sparcdb/third_party/zstd/decompress/zstd_ddict.cpp src/sparcdb/third_party/zstd/decompress/zstd_decompress.cpp src/sparcdb/third_party/zstd/decompress/zstd_decompress_block.cpp src/sparcdb/third_party/zstd/deprecated/zbuff_common.cpp src/sparcdb/third_party/zstd/deprecated/zbuff_compress.cpp src/sparcdb/third_party/zstd/deprecated/zbuff_decompress.cpp src/sparcdb/third_party/zstd/dict/cover.cpp src/sparcdb/third_party/zstd/dict/divsufsort.cpp src/sparcdb/third_party/zstd/dict/fastcover.cpp src/sparcdb/third_party/zstd/dict/zdict.cpp src/sparcdb/extension/core_functions/core_functions_extension.cpp src/sparcdb/extension/core_functions/lambda_functions.cpp src/sparcdb/extension/core_functions/function_list.cpp src/sparcdb/ub_extension_core_functions_aggregate_nested.cpp src/sparcdb/ub_extension_core_functions_aggregate_holistic.cpp src/sparcdb/ub_extension_core_functions_aggregate_regression.cpp src/sparcdb/ub_extension_core_functions_aggregate_algebraic.cpp src/sparcdb/ub_extension_core_functions_aggregate_distributive.cpp src/sparcdb/ub_extension_core_functions_scalar_string.cpp src/sparcdb/ub_extension_core_functions_scalar_enum.cpp src/sparcdb/ub_extension_core_functions_scalar_blob.cpp src/sparcdb/ub_extension_core_functions_scalar_map.cpp src/sparcdb/ub_extension_core_functions_scalar_array.cpp src/sparcdb/ub_extension_core_functions_scalar_bit.cpp src/sparcdb/ub_extension_core_functions_scalar_union.cpp src/sparcdb/ub_extension_core_functions_scalar_debug.cpp src/sparcdb/ub_extension_core_functions_scalar_struct.cpp src/sparcdb/ub_extension_core_functions_scalar_random.cpp src/sparcdb/ub_extension_core_functions_scalar_date.cpp src/sparcdb/ub_extension_core_functions_scalar_list.cpp src/sparcdb/ub_extension_core_functions_scalar_math.cpp src/sparcdb/ub_extension_core_functions_scalar_operators.cpp src/sparcdb/ub_extension_core_functions_scalar_generic.cpp src/sparcdb/extension/parquet/parquet_extension.cpp src/sparcdb/extension/parquet/parquet_file_metadata_cache.cpp src/sparcdb/extension/parquet/serialize_parquet.cpp src/sparcdb/extension/parquet/parquet_metadata.cpp src/sparcdb/extension/parquet/parquet_crypto.cpp src/sparcdb/extension/parquet/parquet_float16.cpp src/sparcdb/extension/parquet/parquet_writer.cpp src/sparcdb/extension/parquet/parquet_statistics.cpp src/sparcdb/extension/parquet/column_reader.cpp src/sparcdb/extension/parquet/parquet_reader.cpp src/sparcdb/extension/parquet/column_writer.cpp src/sparcdb/extension/parquet/geo_parquet.cpp src/sparcdb/extension/parquet/parquet_timestamp.cpp src/sparcdb/extension/parquet/parquet_multi_file_info.cpp src/sparcdb/extension/parquet/zstd_file_system.cpp src/sparcdb/ub_extension_parquet_decoder.cpp src/sparcdb/ub_extension_parquet_writer.cpp src/sparcdb/ub_extension_parquet_reader.cpp src/sparcdb/third_party/parquet/parquet_types.cpp src/sparcdb/third_party/thrift/thrift/protocol/TProtocol.cpp src/sparcdb/third_party/thrift/thrift/transport/TTransportException.cpp src/sparcdb/third_party/thrift/thrift/transport/TBufferTransports.cpp src/sparcdb/third_party/snappy/snappy.cc src/sparcdb/third_party/snappy/snappy-sinksource.cc src/sparcdb/third_party/lz4/lz4.cpp src/sparcdb/third_party/brotli/common/constants.cpp src/sparcdb/third_party/brotli/common/context.cpp src/sparcdb/third_party/brotli/common/dictionary.cpp src/sparcdb/third_party/brotli/common/platform.cpp src/sparcdb/third_party/brotli/common/shared_dictionary.cpp src/sparcdb/third_party/brotli/common/transform.cpp src/sparcdb/third_party/brotli/dec/bit_reader.cpp src/sparcdb/third_party/brotli/dec/decode.cpp src/sparcdb/third_party/brotli/dec/huffman.cpp src/sparcdb/third_party/brotli/dec/state.cpp src/sparcdb/third_party/brotli/enc/backward_references.cpp src/sparcdb/third_party/brotli/enc/backward_references_hq.cpp src/sparcdb/third_party/brotli/enc/bit_cost.cpp src/sparcdb/third_party/brotli/enc/block_splitter.cpp src/sparcdb/third_party/brotli/enc/brotli_bit_stream.cpp src/sparcdb/third_party/brotli/enc/cluster.cpp src/sparcdb/third_party/brotli/enc/command.cpp src/sparcdb/third_party/brotli/enc/compound_dictionary.cpp src/sparcdb/third_party/brotli/enc/compress_fragment.cpp src/sparcdb/third_party/brotli/enc/compress_fragment_two_pass.cpp src/sparcdb/third_party/brotli/enc/dictionary_hash.cpp src/sparcdb/third_party/brotli/enc/encode.cpp src/sparcdb/third_party/brotli/enc/encoder_dict.cpp src/sparcdb/third_party/brotli/enc/entropy_encode.cpp src/sparcdb/third_party/brotli/enc/fast_log.cpp src/sparcdb/third_party/brotli/enc/histogram.cpp src/sparcdb/third_party/brotli/enc/literal_cost.cpp src/sparcdb/third_party/brotli/enc/memory.cpp src/sparcdb/third_party/brotli/enc/metablock.cpp src/sparcdb/third_party/brotli/enc/static_dict.cpp src/sparcdb/third_party/brotli/enc/utf8_util.cpp src/sparcdb/extension/icu/./icu-datesub.cpp src/sparcdb/extension/icu/./icu_extension.cpp src/sparcdb/extension/icu/./icu-list-range.cpp src/sparcdb/extension/icu/./icu-strptime.cpp src/sparcdb/extension/icu/./icu-dateadd.cpp src/sparcdb/extension/icu/./icu-table-range.cpp src/sparcdb/extension/icu/./icu-current.cpp src/sparcdb/extension/icu/./icu-timebucket.cpp src/sparcdb/extension/icu/./icu-timezone.cpp src/sparcdb/extension/icu/./icu-datepart.cpp src/sparcdb/extension/icu/./icu-datefunc.cpp src/sparcdb/extension/icu/./icu-makedate.cpp src/sparcdb/extension/icu/./icu-datetrunc.cpp src/sparcdb/ub_extension_icu_third_party_icu_common.cpp src/sparcdb/ub_extension_icu_third_party_icu_i18n.cpp src/sparcdb/extension/icu/third_party/icu/stubdata/stubdata.cpp src/sparcdb/extension/json/json_extension.cpp src/sparcdb/extension/json/json_enums.cpp src/sparcdb/extension/json/json_multi_file_info.cpp src/sparcdb/extension/json/json_reader.cpp src/sparcdb/extension/json/json_serializer.cpp src/sparcdb/extension/json/json_common.cpp src/sparcdb/extension/json/json_functions.cpp src/sparcdb/extension/json/serialize_json.cpp src/sparcdb/extension/json/json_scan.cpp src/sparcdb/extension/json/json_deserializer.cpp src/sparcdb/ub_extension_json_json_functions.cpp)

add_library(sparcdb_core_obj OBJECT ${CORE_OBJECT_FILES})
target_compile_definitions(sparcdb_core_obj PRIVATE 
  -DSPARCDB_STATIC_BUILD
  -DSPARCDB_EXTENSION_AUTOLOAD_DEFAULT
  -DSPARCDB_EXTENSION_AUTOINSTALL_DEFAULT )
if(WIN32)
  target_compile_options(sparcdb_core_obj PRIVATE /bigobj)
endif()

set(ALL_OBJECT_FILES ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:sparcdb_core_obj>)
if(WIN32)
  list(APPEND ALL_OBJECT_FILES
    sparcdb_odbc.def
    ${CMAKE_CURRENT_BINARY_DIR}/datasparc_odbc_jdbc_bridge.rc)
endif()

add_library(datasparc_odbc_jdbc_bridge SHARED ${ALL_OBJECT_FILES})
target_compile_definitions(datasparc_odbc_jdbc_bridge PRIVATE -DSPARCDB_STATIC_BUILD)
if(JDBC_DRIVER_AVAILABLE)
  target_compile_definitions(datasparc_odbc_jdbc_bridge PRIVATE -DJDBC_DRIVER_AVAILABLE)
  # Add JNI library linking with proper paths
  if(WIN32)
    target_link_libraries(datasparc_odbc_jdbc_bridge ${JNI_LIBRARIES})
    target_link_directories(datasparc_odbc_jdbc_bridge PRIVATE ${JNI_LIBRARY_DIRS})
  else()
    target_link_libraries(datasparc_odbc_jdbc_bridge ${JNI_LIBRARIES})
  endif()
else()
  target_compile_definitions(datasparc_odbc_jdbc_bridge PRIVATE -DJDBC_DRIVER_MISSING)
endif()
if(WIN32)
  target_compile_options(datasparc_odbc_jdbc_bridge PRIVATE /bigobj)
endif()

set_target_properties(datasparc_odbc_jdbc_bridge PROPERTIES 
    DEFINE_SYMBOL "SPARCDB_ODBC_API"
    OUTPUT_NAME "datasparc_odbc_jdbc_bridge")
target_link_libraries(datasparc_odbc_jdbc_bridge ${LINK_LIB_LIST} )
target_link_libraries(datasparc_odbc_jdbc_bridge Threads::Threads ${SPARCDB_SYSTEM_LIBS})
target_include_directories(datasparc_odbc_jdbc_bridge PRIVATE ${JNI_INCLUDE_DIRS})
if(NOT WIN32)
  if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(datasparc_odbc_jdbc_bridge PRIVATE
      -Bsymbolic
      -Bsymbolic-functions
      -fvisibility=hidden
      -Wl,--version-script=${CMAKE_CURRENT_LIST_DIR}/sparcdb_odbc.map)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_link_options(datasparc_odbc_jdbc_bridge PRIVATE
      -fvisibility=hidden
      -Wl,-exported_symbols_list,${CMAKE_CURRENT_LIST_DIR}/sparcdb_odbc.exp)
  endif()
endif()

if(NOT CLANG_TIDY)
  add_subdirectory(test)
endif()
