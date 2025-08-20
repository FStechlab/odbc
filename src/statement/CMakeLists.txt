add_library(odbc_statement OBJECT statement.cpp statement_functions.cpp)
target_include_directories(odbc_statement PRIVATE ${JNI_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_compile_definitions(odbc_statement PRIVATE -DSPARCDB_STATIC_BUILD)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:odbc_statement>
    PARENT_SCOPE)
