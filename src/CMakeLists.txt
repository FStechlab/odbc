add_subdirectory(common)
add_subdirectory(connect)
add_subdirectory(statement)
add_subdirectory(widechar)

add_library(
  odbc_src OBJECT
  driver.cpp
  prepared.cpp
  result.cpp
  api_info.cpp
  empty_stubs.cpp
  descriptor.cpp
  parameter_descriptor.cpp
  row_descriptor.cpp
  cursor.cpp
  jdbc_bridge.cpp
  jdbc_catalog.cpp
  jdbc_statement.cpp
  debug_segv.cpp)

target_compile_definitions(odbc_src PRIVATE -DSPARCDB_STATIC_BUILD)
if(JDBC_DRIVER_AVAILABLE)
  target_compile_definitions(odbc_src PRIVATE -DJDBC_DRIVER_AVAILABLE)
else()
  target_compile_definitions(odbc_src PRIVATE -DJDBC_DRIVER_MISSING)
endif()
target_include_directories(odbc_src PRIVATE ${JNI_INCLUDE_DIRS})

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:odbc_src>
    PARENT_SCOPE)
