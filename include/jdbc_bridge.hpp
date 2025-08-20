#pragma once

#ifdef JDBC_DRIVER_AVAILABLE
#include <jni.h>
#endif
#include <string>
#include <memory>

namespace com {
namespace datasparc {

class JDBCBridge {
public:
    JDBCBridge();
    ~JDBCBridge();

    // Initialize JVM and JDBC environment
    bool Initialize(const std::string &jdbc_jar_path,
                    const std::string &java_home_path,
                    const std::string &jdbc_driver_class);
    
    // Connect to Datasparc JDBC backend
    bool Connect(const std::string& jdbc_url, const std::string& username = "", const std::string& password = "");
    
    // Execute SQL query
    bool ExecuteQuery(const std::string& sql);
    
    // Result set navigation
    bool NextRow();
    bool HasResults() const;
    
    // Result set data access
    std::string GetColumnValue(int columnIndex);
    // Indicates whether the last column read was SQL NULL
    bool ColumnWasNull() const { return last_was_null_; }
    int GetColumnCount();
    std::string GetColumnName(int columnIndex);
    std::string GetColumnTypeName(int columnIndex);
    int GetColumnType(int columnIndex); // SQL type code
    
    // Get schema information
    bool GetCatalogs();
    // Optionally filter by catalog name. When empty, returns all schemas.
    bool GetSchemas(const std::string &catalog_name = "");
    // Non-intrusively log available catalogs to the debug log without altering current JDBC result state
    bool LogCatalogs();
    
    // Get table information
    // All parameters support SQL pattern syntax (use "%" for all). Empty string will be treated as null where appropriate.
    bool GetTables(const std::string &catalog_name,
                   const std::string &schema_name,
                   const std::string &table_name,
                   const std::string &table_type);
    
    // Get column information
    bool GetColumns(const std::string& schema, const std::string& table);
    
    // Cleanup
    void Disconnect();
    
    // Check if connected
    bool IsConnected() const { return connected_; }
    
    // Get result file path for ODBC integration
    std::string GetResultFilePath() const;
    // Last error captured from JNI/JDBC layer
    const std::string &LastError() const { return last_error_; }

private:
#ifdef JDBC_DRIVER_AVAILABLE
    // Single JVM per process
    static JavaVM *jvm_;
    static JNIEnv *env_;
    jobject connection_;
    jobject statement_;
    jobject result_set_;
    jobject result_set_metadata_;
    // Cached JNI method IDs for performance
    jmethodID rs_next_method_ = nullptr;
#endif
    bool connected_;
    int column_count_;
    bool has_current_result_;
    int current_row_; // Current row for mock data
    std::string last_error_;
    bool last_was_null_{};
    
    // Helper methods
#ifdef JDBC_DRIVER_AVAILABLE
    bool CreateJVM(const std::string &jdbc_jar_path,
                   const std::string &java_home_path);
    void DestroyJVM();
    bool LoadJDBCDriver(const std::string &jdbc_driver_class);
    // Ensure the current native thread is attached to the JVM and return a valid JNIEnv*
    // This function is safe to call multiple times from the same thread.
    JNIEnv *GetJNIEnv();
    // Capture current Java exception into a string and clear it. Returns empty string if none.
    std::string DescribeAndClearJavaException();
    jstring CreateJString(const std::string& str);
    std::string JStringToString(jstring jstr);
    // Cache frequently used ResultSet methods when a new result set is installed
    void CacheResultSetMethods();
#endif
};

} // namespace datasparc
} // namespace com