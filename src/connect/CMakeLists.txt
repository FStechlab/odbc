add_library(odbc_connect OBJECT connect.cpp connection.cpp driver_connect.cpp)
target_include_directories(odbc_connect PRIVATE ${JNI_INCLUDE_DIRS})
target_include_directories(odbc_connect PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_compile_definitions(odbc_connect PRIVATE -DSPARCDB_STATIC_BUILD)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:odbc_connect>
    PARENT_SCOPE)
