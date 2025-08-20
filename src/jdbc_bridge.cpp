#include "jdbc_bridge.hpp"
#include "debug_segv.hpp"
#include <iostream>
#include <fstream>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace com {
namespace datasparc {

// Static JVM globals
#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::LogCatalogs() {
    if (!connected_ || !connection_) return false;
    if (!GetJNIEnv()) return false;

    try {
        // Get DatabaseMetaData
        jclass connection_class = env_->GetObjectClass(connection_);
        if (!connection_class) return false;
        jmethodID get_metadata = env_->GetMethodID(connection_class, "getMetaData", "()Ljava/sql/DatabaseMetaData;");
        if (!get_metadata) { env_->DeleteLocalRef(connection_class); return false; }
        jobject metadata = env_->CallObjectMethod(connection_, get_metadata);
        if (env_->ExceptionCheck() || !metadata) {
            DescribeAndClearJavaException();
            env_->DeleteLocalRef(connection_class);
            return false;
        }

        // Call getCatalogs
        jclass metadata_class = env_->GetObjectClass(metadata);
        jmethodID get_catalogs = env_->GetMethodID(metadata_class, "getCatalogs", "()Ljava/sql/ResultSet;");
        if (!get_catalogs) {
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        jobject rs = env_->CallObjectMethod(metadata, get_catalogs);
        if (env_->ExceptionCheck() || !rs) {
            DescribeAndClearJavaException();
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(connection_class);
            return false;
        }

        // Iterate and log TABLE_CAT
        jclass rs_class = env_->GetObjectClass(rs);
        jmethodID next_m = env_->GetMethodID(rs_class, "next", "()Z");
        jmethodID get_string_by_name = env_->GetMethodID(rs_class, "getString", "(Ljava/lang/String;)Ljava/lang/String;");
        jstring table_cat = CreateJString("TABLE_CAT");
        int count = 0;
        SEGV_LOG("Listing catalogs after connection...");
        while (env_->CallBooleanMethod(rs, next_m) == JNI_TRUE) {
            jstring cat = (jstring)env_->CallObjectMethod(rs, get_string_by_name, table_cat);
            std::string cat_str = JStringToString(cat);
            if (cat) env_->DeleteLocalRef(cat);
            SEGV_LOG(std::string("Catalog ") + std::to_string(++count) + ": " + cat_str);
        }
        SEGV_LOG(std::string("Total catalogs: ") + std::to_string(count));

        // Cleanup locals
        env_->DeleteLocalRef(table_cat);
        env_->DeleteLocalRef(rs_class);
        env_->DeleteLocalRef(rs);
        env_->DeleteLocalRef(metadata_class);
        env_->DeleteLocalRef(metadata);
        env_->DeleteLocalRef(connection_class);
        return true;
    } catch (...) {
        return false;
    }
}
bool JDBCBridge::GetCatalogs() {
    if (!connected_ || !connection_) return false;
    if (!GetJNIEnv()) return false;

    try {
        jclass connection_class = env_->GetObjectClass(connection_);
        jmethodID get_metadata_method = env_->GetMethodID(connection_class, "getMetaData",
                                                         "()Ljava/sql/DatabaseMetaData;");

        jobject metadata = env_->CallObjectMethod(connection_, get_metadata_method);
        if (!metadata) return false;

        jclass metadata_class = env_->GetObjectClass(metadata);
        jmethodID get_catalogs_method = env_->GetMethodID(metadata_class, "getCatalogs",
                                                         "()Ljava/sql/ResultSet;");

        jobject local_rs = env_->CallObjectMethod(metadata, get_catalogs_method);
        if (!local_rs) {
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (result_set_) {
            env_->DeleteGlobalRef(result_set_);
            result_set_ = nullptr;
        }
        result_set_ = env_->NewGlobalRef(local_rs);
        env_->DeleteLocalRef(local_rs);

        // Ensure cached ResultSet methods match the new result set
        CacheResultSetMethods();

        // Cache metadata and column count
        jclass rs_class = env_->GetObjectClass(result_set_);
        jmethodID get_md = env_->GetMethodID(rs_class, "getMetaData", "()Ljava/sql/ResultSetMetaData;");
        env_->DeleteLocalRef(rs_class);
        jobject local_md = env_->CallObjectMethod(result_set_, get_md);
        if (local_md) {
            if (result_set_metadata_) {
                env_->DeleteGlobalRef(result_set_metadata_);
                result_set_metadata_ = nullptr;
            }
            result_set_metadata_ = env_->NewGlobalRef(local_md);
            env_->DeleteLocalRef(local_md);
            jclass md_class = env_->GetObjectClass(result_set_metadata_);
            jmethodID get_cc = env_->GetMethodID(md_class, "getColumnCount", "()I");
            column_count_ = env_->CallIntMethod(result_set_metadata_, get_cc);
            env_->DeleteLocalRef(md_class);
        } else {
            column_count_ = 0;
        }
        // Cursor starts before first row; fetch will advance
        has_current_result_ = false;
        current_row_ = 0;

        env_->DeleteLocalRef(metadata);
        env_->DeleteLocalRef(metadata_class);
        env_->DeleteLocalRef(connection_class);

        return result_set_ != nullptr;
    } catch (...) {
        std::cerr << "Exception during catalog retrieval" << std::endl;
        return false;
    }
}
#else
bool JDBCBridge::GetCatalogs() { return false; }
#endif
#ifndef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::LogCatalogs() { return false; }
#endif
#ifdef JDBC_DRIVER_AVAILABLE
JavaVM *JDBCBridge::jvm_ = nullptr;
JNIEnv *JDBCBridge::env_ = nullptr;
#endif

JDBCBridge::JDBCBridge() 
#ifdef JDBC_DRIVER_AVAILABLE
    : connection_(nullptr), 
      statement_(nullptr), result_set_(nullptr), result_set_metadata_(nullptr), 
      connected_(false), column_count_(0), has_current_result_(false), current_row_(0)
#else
    : connected_(false), column_count_(0), has_current_result_(false), current_row_(0)
#endif
{
}

JDBCBridge::~JDBCBridge() {
    Disconnect();
#ifdef JDBC_DRIVER_AVAILABLE
    // Keep JVM alive for process lifetime (singleton)
#endif
}

bool JDBCBridge::Initialize(const std::string &jdbc_jar_path,
                            const std::string &java_home_path,
                            const std::string &jdbc_driver_class) {
    SEGV_LOG("Initializing JDBC Bridge with real JDBC driver");
    SEGV_LOG_FUNC("JDBCBridge::Initialize");
    last_error_.clear();
    
#ifdef JDBC_DRIVER_AVAILABLE
    // Create JVM once per process
    if (!jvm_ || !env_) {
        if (!CreateJVM(jdbc_jar_path, java_home_path)) {
            return false;
        }
    } else {
        SEGV_LOG("JVM already exists - reusing existing instance");
    }
    // Ensure we have a valid JNIEnv for this thread before loading the driver
    if (!GetJNIEnv()) {
        SEGV_LOG("Failed to get JNIEnv for current thread during Initialize");
        last_error_ = "Failed to get JNIEnv";
        return false;
    }
    return LoadJDBCDriver(jdbc_driver_class);
#else
    SEGV_LOG("JDBC driver not available - using fallback mode");
    return true; // Return true to continue without JVM
#endif
}

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::CreateJVM(const std::string &jdbc_jar_path, const std::string &java_home_path) {
    SEGV_LOG("Creating JVM for JDBC bridge");
    
    // Ensure jvm.dll is discoverable by the loader when Excel hosts the driver
    // Try to load it explicitly from JAVA_HOME and common install locations
#ifdef _WIN32
    HMODULE jvm_module = NULL;
    std::vector<std::string> candidate_paths;
    if (!java_home_path.empty()) {
        candidate_paths.push_back(java_home_path + "\\bin\\server\\jvm.dll");
        candidate_paths.push_back(java_home_path + "\\jre\\bin\\server\\jvm.dll");
        candidate_paths.push_back(java_home_path + "\\jre\\bin\\client\\jvm.dll");
    }
    char java_home_buf[MAX_PATH] = {0};
    DWORD java_home_len = GetEnvironmentVariableA("JAVA_HOME", java_home_buf, MAX_PATH);
    if (java_home_len > 0 && java_home_len < MAX_PATH) {
        std::string java_home(java_home_buf);
        candidate_paths.push_back(java_home + "\\bin\\server\\jvm.dll");
        candidate_paths.push_back(java_home + "\\jre\\bin\\server\\jvm.dll");
        candidate_paths.push_back(java_home + "\\jre\\bin\\client\\jvm.dll");
    }
    // Fallbacks for common JDK installs
    candidate_paths.push_back("C:\\Program Files\\Java\\jdk-21\\bin\\server\\jvm.dll");
    candidate_paths.push_back("C:\\Program Files\\Java\\jdk-17\\bin\\server\\jvm.dll");
    candidate_paths.push_back("C:\\Program Files (x86)\\Java\\jdk-17\\bin\\server\\jvm.dll");

    for (const auto &dll_path : candidate_paths) {
        DWORD attrs = GetFileAttributesA(dll_path.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            continue;
        }
        // Add the containing directory so dependent DLLs (e.g., jli.dll) can be resolved
        std::string bin_dir = dll_path.substr(0, dll_path.find_last_of("\\/"));
        SetDllDirectoryA(bin_dir.c_str());
        jvm_module = LoadLibraryA(dll_path.c_str());
        if (jvm_module) {
            SEGV_LOG(std::string("Loaded jvm.dll from: ") + dll_path);
                break;
        } else {
            SEGV_LOG(std::string("LoadLibrary failed for: ") + dll_path);
        }
    }
    if (!jvm_module) {
        SEGV_LOG("Could not locate jvm.dll. Ensure JAVA_HOME is set to a 64-bit JDK.");
        return false;
    }
#endif

    // Initialize JVM options
    std::string classpath_opt = std::string("-Djava.class.path=") + jdbc_jar_path;
    JavaVMOption options[2];
    options[0].optionString = const_cast<char*>(classpath_opt.c_str());
    options[1].optionString = const_cast<char*>("-Xmx128m");
    
    JavaVMInitArgs vm_args;
    vm_args.version = JNI_VERSION_1_8;
    vm_args.nOptions = 2;
    vm_args.options = options;
    // Be tolerant to unknown options in some JVMs
    vm_args.ignoreUnrecognized = JNI_TRUE;

    SEGV_LOG("Calling JNI_CreateJavaVM");
    jint result = JNI_CreateJavaVM(&jvm_, (void**)&env_, &vm_args);
    if (result != JNI_OK) {
        SEGV_LOG("Failed to create JVM with error code: " + std::to_string(result));
        std::cerr << "Failed to create JVM with error code: " << result << std::endl;
        last_error_ = std::string("JNI_CreateJavaVM failed: ") + std::to_string(result);
        return false;
    }
    
    SEGV_LOG("JVM created successfully");
    return true;
}

void JDBCBridge::DestroyJVM() {
    if (jvm_) {
        jvm_->DestroyJavaVM();
        jvm_ = nullptr;
        env_ = nullptr;
    }
}

bool JDBCBridge::LoadJDBCDriver(const std::string &jdbc_driver_class) {
    if (!GetJNIEnv()) return false;

    try {
        SEGV_LOG("Loading JDBC driver class");
        
        // Convert dot notation to slash notation for JNI
        std::string driver_class_slash = jdbc_driver_class;
        for (auto &ch : driver_class_slash) {
            if (ch == '.') ch = '/';
        }
        // Load driver class using the configured class name
        jclass driverClass = env_->FindClass(driver_class_slash.c_str());
        if (driverClass == nullptr) {
            SEGV_LOG("Driver class not found");
            last_error_ = "Driver class not found: " + jdbc_driver_class;
            return false;
        }
        
        SEGV_LOG("Driver class loaded successfully");
        
        // Load and register driver
        jmethodID constructor = env_->GetMethodID(driverClass, "<init>", "()V");
        if (constructor == nullptr) {
            SEGV_LOG("Driver constructor not found");
            last_error_ = "Driver constructor not found";
            return false;
        }
        
        jobject driver = env_->NewObject(driverClass, constructor);
        if (driver == nullptr) {
            SEGV_LOG("Failed to create driver instance");
            last_error_ = "Failed to create driver instance";
            return false;
        }
        
        // Get DriverManager class
        jclass driverManagerClass = env_->FindClass("java/sql/DriverManager");
        if (driverManagerClass == nullptr) {
            SEGV_LOG("DriverManager class not found");
            last_error_ = "DriverManager class not found";
            return false;
        }
        
        // Register driver
        jmethodID registerDriver = env_->GetStaticMethodID(driverManagerClass, "registerDriver", "(Ljava/sql/Driver;)V");
        if (registerDriver == nullptr) {
            SEGV_LOG("registerDriver method not found");
            last_error_ = "DriverManager.registerDriver not found";
            return false;
        }
        
        env_->CallStaticVoidMethod(driverManagerClass, registerDriver, driver);
        SEGV_LOG("Driver registered successfully");
        
        return true;
        
    } catch (...) {
        SEGV_LOG("Exception while loading JDBC driver");
        last_error_ = "Exception while loading JDBC driver";
        return false;
    }
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::Connect(const std::string& jdbc_url, const std::string& username, const std::string& password) {
    SEGV_LOG_FUNC("JDBCBridge::Connect");
    SEGV_LOG("Attempting JDBC connection to: " + jdbc_url);
    last_error_.clear();
    
    if (!GetJNIEnv()) {
        SEGV_LOG("No JVM environment available");
        last_error_ = "No JVM environment available";
        return false;
    }
    // Reuse existing connection if already connected
    if (connected_ && connection_) {
        SEGV_LOG("Already connected - reusing existing JDBC connection");
        return true;
    }
    
    try {
        SEGV_LOG("Establishing connection...");
        
        // Get DriverManager class
        jclass driverManagerClass = env_->FindClass("java/sql/DriverManager");
        if (driverManagerClass == nullptr) {
            SEGV_LOG("DriverManager class not found");
            last_error_ = "DriverManager class not found";
            return false;
        }
        
        // Connection parameters
        jstring jdbcUrl = CreateJString(jdbc_url);
        jstring username_jstr = CreateJString(username);
        jstring password_jstr = CreateJString(password);
        
        // Prefer Properties-based getConnection first
        SEGV_LOG("Calling DriverManager.getConnection (url, Properties) first");
        jclass propertiesClass = env_->FindClass("java/util/Properties");
        jobject connection = nullptr;
        std::string props_err;
        if (propertiesClass) {
            jmethodID propertiesCtor = env_->GetMethodID(propertiesClass, "<init>", "()V");
            jobject props = env_->NewObject(propertiesClass, propertiesCtor);
            jmethodID putMethod = env_->GetMethodID(propertiesClass, "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");
            if (props && putMethod) {
                if (!username.empty()) {
                    jstring kUser = CreateJString("user");
                    env_->CallObjectMethod(props, putMethod, kUser, username_jstr);
                    env_->DeleteLocalRef(kUser);
                }
                if (!password.empty()) {
                    jstring kPassword = CreateJString("password");
                    env_->CallObjectMethod(props, putMethod, kPassword, password_jstr);
                    env_->DeleteLocalRef(kPassword);
                }
                jmethodID getConnectionProps = env_->GetStaticMethodID(driverManagerClass, "getConnection", "(Ljava/lang/String;Ljava/util/Properties;)Ljava/sql/Connection;");
                if (getConnectionProps) {
                    connection = env_->CallStaticObjectMethod(driverManagerClass, getConnectionProps, jdbcUrl, props);
        if (env_->ExceptionCheck()) {
                        SEGV_LOG("Connection failed with exception (properties-first attempt)");
                        props_err = DescribeAndClearJavaException();
                        connection = nullptr;
                    }
                } else {
                    props_err = "DriverManager.getConnection(url, Properties) signature not found";
                }
            }
            env_->DeleteLocalRef(props);
            env_->DeleteLocalRef(propertiesClass);
        } else {
            props_err = "java.util.Properties class not found";
        }

        // If Properties path failed, fallback to (url, user, password)
        if (!connection) {
            jmethodID getConnection = env_->GetStaticMethodID(driverManagerClass, "getConnection", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/sql/Connection;");
            if (!getConnection) {
                last_error_ = props_err.empty() ? "DriverManager.getConnection signatures not found" : props_err + " | getConnection(url, user, password) signature not found";
            return false;
            }
            SEGV_LOG("Falling back to DriverManager.getConnection (url, user, password)");
            connection = env_->CallStaticObjectMethod(driverManagerClass, getConnection, jdbcUrl, username_jstr, password_jstr);
            if (env_->ExceptionCheck() || !connection) {
                std::string userpass_err = env_->ExceptionCheck() ? DescribeAndClearJavaException() : std::string("DriverManager.getConnection(url, user, password) returned null");
                last_error_ = props_err.empty() ? userpass_err : (props_err + " || " + userpass_err);
                return false;
            }
        }
        
        SEGV_LOG("Connection established successfully");
        
        // Store the connection
        connection_ = env_->NewGlobalRef(connection);
        
        // Defer statement creation until first ExecuteQuery to avoid driver-side column index errors during connect
        
        connected_ = true;
        SEGV_LOG("JDBC connection successful");
        return true;
        
    } catch (...) {
        SEGV_LOG("Exception during JDBC connection");
        last_error_ = "Native exception during JDBC connection";
        return false;
    }
}
#else
bool JDBCBridge::Connect(const std::string& jdbc_url, const std::string& username, const std::string& password) {
    connected_ = true;
    return true;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::ExecuteQuery(const std::string& sql) {
    if (!connected_) return false;
    
    if (!GetJNIEnv()) {
        // logging removed
        last_error_ = "No JNIEnv available";
        return false;
    }
    // Lazy-create statement if needed
    if (!statement_) {
        jclass connectionClass = env_->GetObjectClass(connection_);
        // Prefer forward-only/read-only statements and setFetchSize for performance
        jmethodID createStatement = env_->GetMethodID(connectionClass, "createStatement", "()Ljava/sql/Statement;");
        if (!createStatement) {
            last_error_ = "Connection.createStatement not found";
            env_->DeleteLocalRef(connectionClass);
            return false;
        }
        jobject statement = env_->CallObjectMethod(connection_, createStatement);
        if (env_->ExceptionCheck() || !statement) {
            last_error_ = DescribeAndClearJavaException();
            env_->DeleteLocalRef(connectionClass);
            return false;
        }
        statement_ = env_->NewGlobalRef(statement);
        // setFetchSize(1000) if available
        jclass stmtClass = env_->GetObjectClass(statement_);
        jmethodID setFetch = env_->GetMethodID(stmtClass, "setFetchSize", "(I)V");
        if (setFetch) { env_->CallVoidMethod(statement_, setFetch, (jint)1000); if (env_->ExceptionCheck()) DescribeAndClearJavaException(); }
        env_->DeleteLocalRef(stmtClass);
        env_->DeleteLocalRef(statement);
        env_->DeleteLocalRef(connectionClass);
        SEGV_LOG("Statement lazily created");
    }
    
    try {
        // Execute the query using JDBC
        jstring sql_jstr = CreateJString(sql);
        jmethodID execute_query_method = env_->GetMethodID(env_->GetObjectClass(statement_), 
                                                          "executeQuery", 
                                                          "(Ljava/lang/String;)Ljava/sql/ResultSet;");
        
        jobject local_rs = env_->CallObjectMethod(statement_, execute_query_method, sql_jstr);
        if (env_->ExceptionCheck()) {
            std::string jerr = DescribeAndClearJavaException();
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "executeQuery threw: " << jerr << "; sql=\"" << sql << "\"" << std::endl;
            }
            last_error_ = jerr;
            env_->DeleteLocalRef(sql_jstr);
            return false;
        }
        env_->DeleteLocalRef(sql_jstr);
        
        if (!local_rs) {
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "executeQuery returned null ResultSet; sql=\"" << sql << "\"" << std::endl;
            }
            last_error_ = "executeQuery returned null ResultSet";
            return false;
        }
        // Promote to global ref for cross-call stability
        if (result_set_) {
            env_->DeleteGlobalRef(result_set_);
            result_set_ = nullptr;
        }
        result_set_ = env_->NewGlobalRef(local_rs);
        env_->DeleteLocalRef(local_rs);
        
        // Cache frequently used methods on the new ResultSet
        CacheResultSetMethods();

        // Get result set metadata
        jclass result_set_class = env_->GetObjectClass(result_set_);
        jmethodID get_metadata_method = env_->GetMethodID(result_set_class, "getMetaData", 
                                                         "()Ljava/sql/ResultSetMetaData;");
        jobject local_md = env_->CallObjectMethod(result_set_, get_metadata_method);
        if (env_->ExceptionCheck()) {
            std::string jerr = DescribeAndClearJavaException();
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "ResultSet.getMetaData threw: " << jerr << std::endl;
            }
            return false;
        }
        env_->DeleteLocalRef(result_set_class);
        
        if (!local_md) {
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "getMetaData returned null" << std::endl;
            }
            return false;
        }
        if (result_set_metadata_) {
            env_->DeleteGlobalRef(result_set_metadata_);
            result_set_metadata_ = nullptr;
        }
        result_set_metadata_ = env_->NewGlobalRef(local_md);
        env_->DeleteLocalRef(local_md);
        
        // Get column count
        jclass metadata_class = env_->GetObjectClass(result_set_metadata_);
        jmethodID get_column_count_method = env_->GetMethodID(metadata_class, "getColumnCount", "()I");
        column_count_ = env_->CallIntMethod(result_set_metadata_, get_column_count_method);
        if (env_->ExceptionCheck()) {
            std::string jerr = DescribeAndClearJavaException();
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "ResultSetMetaData.getColumnCount threw: " << jerr << std::endl;
            }
            last_error_ = jerr;
            env_->DeleteLocalRef(metadata_class);
            return false;
        }
        env_->DeleteLocalRef(metadata_class);
        
        // Cursor positioned before first row; fetch will advance
        has_current_result_ = false;
        current_row_ = 0;
        
        return true;
        
    } catch (...) {
        // logging removed
        return false;
    }
}
#else
bool JDBCBridge::ExecuteQuery(const std::string& sql) {
    // Fallback implementation when JDBC driver is not available
    // logging removed
    
    return true;
}
#endif


#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::NextRow() {
    // logging removed
    
    if (!result_set_) {
        // logging removed
        return false;
    }
    
    if (!GetJNIEnv()) {
        // logging removed
        return false;
    }
    
    try {
        // logging removed
        // Use cached next() if available
        jboolean has_next;
        if (rs_next_method_) {
            has_next = env_->CallBooleanMethod(result_set_, rs_next_method_);
        } else {
            jclass rs_class = env_->GetObjectClass(result_set_);
            if (!rs_class) return false;
            jmethodID next_method = env_->GetMethodID(rs_class, "next", "()Z");
            if (!next_method) { env_->DeleteLocalRef(rs_class); return false; }
            has_next = env_->CallBooleanMethod(result_set_, next_method);
            env_->DeleteLocalRef(rs_class);
        }
        if (env_->ExceptionCheck()) {
            // logging removed
            DescribeAndClearJavaException();
            has_current_result_ = false;
            last_was_null_ = true;
            return false;
        }
        
        has_current_result_ = (has_next == JNI_TRUE);
        // Reset null flag on row move
        last_was_null_ = false;
        
        if (has_current_result_) { current_row_++; }
        
        return has_current_result_;
    } catch (...) {
    // logging removed
        return false;
    }
}
#else
bool JDBCBridge::NextRow() {
    // Fallback implementation when JDBC driver is not available
    return false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::HasResults() const {
    // logging removed
    // ResultSet presence indicates results are available; cursor may be before first row
    bool result = (result_set_ != nullptr);
    // logging removed
    return result;
}
#else
bool JDBCBridge::HasResults() const {
    return false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
std::string JDBCBridge::GetColumnValue(int columnIndex) {
    if (!has_current_result_) { last_was_null_ = true; return std::string(); }
    if (!result_set_) { last_was_null_ = true; return std::string(); }
    if (!GetJNIEnv()) { last_was_null_ = true; return std::string(); }
    
    try {
        jclass rs_class = env_->GetObjectClass(result_set_);
        jmethodID get_string_method = env_->GetMethodID(rs_class, "getString", "(I)Ljava/lang/String;");
        
        // Prefer typed getters for DATE/TIME/TIMESTAMP to avoid epoch numerics from some drivers
        jstring value = nullptr;
        int jdbc_type = GetColumnType(columnIndex);
        bool used_typed_getter = false;
        if (jdbc_type == 91 /* DATE */) {
            jmethodID mid = env_->GetMethodID(rs_class, "getDate", "(I)Ljava/sql/Date;");
            if (mid) {
                jobject dobj = env_->CallObjectMethod(result_set_, mid, columnIndex);
                if (!env_->ExceptionCheck() && dobj) {
                    jclass dc = env_->GetObjectClass(dobj);
                    jmethodID to_string = env_->GetMethodID(dc, "toString", "()Ljava/lang/String;");
                    if (to_string) value = (jstring)env_->CallObjectMethod(dobj, to_string);
                    env_->DeleteLocalRef(dc);
                    env_->DeleteLocalRef(dobj);
                    used_typed_getter = true;
                } else {
                    DescribeAndClearJavaException();
                }
            }
        } else if (jdbc_type == 92 /* TIME */) {
            jmethodID mid = env_->GetMethodID(rs_class, "getTime", "(I)Ljava/sql/Time;");
            if (mid) {
                jobject tobj = env_->CallObjectMethod(result_set_, mid, columnIndex);
                if (!env_->ExceptionCheck() && tobj) {
                    jclass tc = env_->GetObjectClass(tobj);
                    jmethodID to_string = env_->GetMethodID(tc, "toString", "()Ljava/lang/String;");
                    if (to_string) value = (jstring)env_->CallObjectMethod(tobj, to_string);
                    env_->DeleteLocalRef(tc);
                    env_->DeleteLocalRef(tobj);
                    used_typed_getter = true;
                } else {
                    DescribeAndClearJavaException();
                }
            }
        } else if (jdbc_type == 93 /* TIMESTAMP */) {
            jmethodID mid = env_->GetMethodID(rs_class, "getTimestamp", "(I)Ljava/sql/Timestamp;");
            if (mid) {
                jobject tsobj = env_->CallObjectMethod(result_set_, mid, columnIndex);
                if (!env_->ExceptionCheck() && tsobj) {
                    jclass tsc = env_->GetObjectClass(tsobj);
                    jmethodID to_string = env_->GetMethodID(tsc, "toString", "()Ljava/lang/String;");
                    if (to_string) value = (jstring)env_->CallObjectMethod(tsobj, to_string);
                    env_->DeleteLocalRef(tsc);
                    env_->DeleteLocalRef(tsobj);
                    used_typed_getter = true;
                } else {
                    DescribeAndClearJavaException();
                }
            }
        }

        if (!value) {
            // Fallback: use getObject().toString() to preserve formatting for driver-specific types
            jmethodID get_object_method = env_->GetMethodID(rs_class, "getObject", "(I)Ljava/lang/Object;");
            jobject obj_val = nullptr;
            if (get_object_method) {
                obj_val = env_->CallObjectMethod(result_set_, get_object_method, columnIndex);
                if (env_->ExceptionCheck()) {
                    DescribeAndClearJavaException();
                    obj_val = nullptr;
                }
            }
            if (obj_val) {
                jclass obj_class = env_->GetObjectClass(obj_val);
                jmethodID to_string = env_->GetMethodID(obj_class, "toString", "()Ljava/lang/String;");
                if (to_string) {
                    value = (jstring)env_->CallObjectMethod(obj_val, to_string);
                }
                env_->DeleteLocalRef(obj_class);
                env_->DeleteLocalRef(obj_val);
            }
        }

        if (!value) {
            // Final fallback: getString
            value = (jstring)env_->CallObjectMethod(result_set_, get_string_method, columnIndex);
        }
        if (env_->ExceptionCheck()) {
            std::string jerr = DescribeAndClearJavaException();
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "ResultSet.getString threw: " << jerr << "; columnIndex=" << columnIndex << std::endl;
            }
        env_->DeleteLocalRef(rs_class);
            last_was_null_ = true;
            return std::string();
        }
        env_->DeleteLocalRef(rs_class);
        if (value) {
            last_was_null_ = false;
            std::string result = JStringToString(value);
            env_->DeleteLocalRef(value);
            return result;
        }
        // Distinguish SQL NULL from empty string: value == null => wasNull
        // Check ResultSet.wasNull() to be precise
        jclass rs_class2 = env_->GetObjectClass(result_set_);
        jmethodID was_null_m = env_->GetMethodID(rs_class2, "wasNull", "()Z");
        jboolean was_null = (was_null_m ? env_->CallBooleanMethod(result_set_, was_null_m) : JNI_TRUE);
        if (env_->ExceptionCheck()) {
            std::string jerr = DescribeAndClearJavaException();
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "ResultSet.wasNull threw: " << jerr << std::endl;
            }
            env_->DeleteLocalRef(rs_class2);
            last_was_null_ = true;
            return std::string();
        }
        env_->DeleteLocalRef(rs_class2);
        last_was_null_ = (was_null == JNI_TRUE);
        return std::string();
    } catch (...) {
        last_was_null_ = true;
        return std::string();
    }
}
#else
std::string JDBCBridge::GetColumnValue(int columnIndex) {
    return "";
}
#endif

int JDBCBridge::GetColumnCount() {
    return column_count_;
}

#ifdef JDBC_DRIVER_AVAILABLE
std::string JDBCBridge::GetColumnName(int columnIndex) {
    
    if (!result_set_metadata_) return "";
    if (!GetJNIEnv()) return "";
    
    try {
        jclass metadata_class = env_->GetObjectClass(result_set_metadata_);
        jmethodID get_column_name_method = env_->GetMethodID(metadata_class, "getColumnName", "(I)Ljava/lang/String;");
        
        jstring name = (jstring)env_->CallObjectMethod(result_set_metadata_, get_column_name_method, columnIndex);
        env_->DeleteLocalRef(metadata_class);
        
        if (name) {
            std::string result = JStringToString(name);
            env_->DeleteLocalRef(name);
            return result;
        }
        return "";
    } catch (...) {
        return "";
    }
}
#else
std::string JDBCBridge::GetColumnName(int columnIndex) {
    return "";
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
std::string JDBCBridge::GetColumnTypeName(int columnIndex) {
    if (!result_set_metadata_) return "";
    if (!GetJNIEnv()) return "";
    
    try {
        jclass metadata_class = env_->GetObjectClass(result_set_metadata_);
        jmethodID get_column_type_name_method = env_->GetMethodID(metadata_class, "getColumnTypeName", "(I)Ljava/lang/String;");
        
        jstring type_name = (jstring)env_->CallObjectMethod(result_set_metadata_, get_column_type_name_method, columnIndex);
        env_->DeleteLocalRef(metadata_class);
        
        if (type_name) {
            std::string result = JStringToString(type_name);
            env_->DeleteLocalRef(type_name);
            return result;
        }
        return "";
    } catch (...) {
        return "";
    }
}
#else
std::string JDBCBridge::GetColumnTypeName(int columnIndex) {
    return "";
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
int JDBCBridge::GetColumnType(int columnIndex) {
    if (!result_set_metadata_) return 0;
    if (!GetJNIEnv()) return 0;
    
    try {
        jclass metadata_class = env_->GetObjectClass(result_set_metadata_);
        jmethodID get_column_type_method = env_->GetMethodID(metadata_class, "getColumnType", "(I)I");
        
        int type = env_->CallIntMethod(result_set_metadata_, get_column_type_method, columnIndex);
        env_->DeleteLocalRef(metadata_class);
        
        return type;
    } catch (...) {
        std::cerr << "Exception during GetColumnType" << std::endl;
        return 0;
    }
}
#else
int JDBCBridge::GetColumnType(int columnIndex) {
    return 0;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::GetSchemas(const std::string &catalog_name) {
    if (!connected_ || !connection_) return false;
    if (!GetJNIEnv()) return false;
    
    try {
        // Get DatabaseMetaData
        jclass connection_class = env_->GetObjectClass(connection_);
        jmethodID get_metadata_method = env_->GetMethodID(connection_class, "getMetaData", 
                                                         "()Ljava/sql/DatabaseMetaData;");
        
        jobject metadata = env_->CallObjectMethod(connection_, get_metadata_method);
        if (!metadata) return false;
        
        // Get schemas
        jclass metadata_class = env_->GetObjectClass(metadata);
        // Prefer getSchemas(catalog, schemaPattern) when catalog filter provided (JDBC 4.1+ in some drivers) else fallback to no-arg getSchemas
        jobject local_rs = nullptr;
        jmethodID get_schemas2 = env_->GetMethodID(metadata_class, "getSchemas", "(Ljava/lang/String;Ljava/lang/String;)Ljava/sql/ResultSet;");
        // Treat ODBC pattern "%" as no catalog filter (null)
        bool has_catalog_filter = !catalog_name.empty() && catalog_name != "%" && catalog_name != "'%\'";
        if (has_catalog_filter && get_schemas2) {
            jstring jcat = CreateJString(catalog_name);
            local_rs = env_->CallObjectMethod(metadata, get_schemas2, jcat, nullptr);
            if (env_->ExceptionCheck()) {
                SEGV_LOG("JDBC getSchemas(catalog, pattern) threw; clearing and falling back to no-arg");
                DescribeAndClearJavaException();
                local_rs = nullptr;
            }
            if (jcat) env_->DeleteLocalRef(jcat);
        }
        if (!local_rs) {
            jmethodID get_schemas0 = env_->GetMethodID(metadata_class, "getSchemas", "()Ljava/sql/ResultSet;");
            local_rs = env_->CallObjectMethod(metadata, get_schemas0);
        }
        if (env_->ExceptionCheck()) {
            SEGV_LOG("JDBC getSchemas threw exception");
            env_->ExceptionDescribe();
            env_->ExceptionClear();
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (!local_rs) {
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (result_set_) {
            env_->DeleteGlobalRef(result_set_);
            result_set_ = nullptr;
        }
        result_set_ = env_->NewGlobalRef(local_rs);
        env_->DeleteLocalRef(local_rs);

        // Cache ResultSet.next() method for this new result set
        CacheResultSetMethods();

        // Cache metadata and column count
        jclass rs_class = env_->GetObjectClass(result_set_);
        jmethodID get_md = env_->GetMethodID(rs_class, "getMetaData", "()Ljava/sql/ResultSetMetaData;");
        env_->DeleteLocalRef(rs_class);
        jobject local_md = env_->CallObjectMethod(result_set_, get_md);
        if (env_->ExceptionCheck()) {
            SEGV_LOG("JDBC ResultSet.getMetaData (schemas) threw exception");
            env_->ExceptionDescribe();
            env_->ExceptionClear();
            // proceed with 0 columns
            local_md = nullptr;
        }
        if (local_md) {
            if (result_set_metadata_) {
                env_->DeleteGlobalRef(result_set_metadata_);
                result_set_metadata_ = nullptr;
            }
            result_set_metadata_ = env_->NewGlobalRef(local_md);
            env_->DeleteLocalRef(local_md);
            jclass md_class = env_->GetObjectClass(result_set_metadata_);
            jmethodID get_cc = env_->GetMethodID(md_class, "getColumnCount", "()I");
            column_count_ = env_->CallIntMethod(result_set_metadata_, get_cc);
            if (env_->ExceptionCheck()) {
                SEGV_LOG("JDBC ResultSetMetaData.getColumnCount (schemas) threw exception");
                env_->ExceptionDescribe();
                env_->ExceptionClear();
                column_count_ = 0;
            }
            env_->DeleteLocalRef(md_class);
        } else {
            column_count_ = 0;
        }
        // Cursor positioned before first row; fetch will advance
        has_current_result_ = false;
        current_row_ = 0;
        
        env_->DeleteLocalRef(metadata);
        env_->DeleteLocalRef(metadata_class);
        env_->DeleteLocalRef(connection_class);
        
        return result_set_ != nullptr;
    } catch (...) {
        std::cerr << "Exception during schema retrieval" << std::endl;
        return false;
    }
}
#else
bool JDBCBridge::GetSchemas(const std::string &catalog_name) {
    return false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::GetTables(const std::string &catalog_name,
                           const std::string &schema_name,
                           const std::string &table_name,
                           const std::string &table_type) {
    if (!connected_ || !connection_) return false;
    if (!GetJNIEnv()) return false;
    
    try {
        // Get DatabaseMetaData
        jclass connection_class = env_->GetObjectClass(connection_);
        jmethodID get_metadata_method = env_->GetMethodID(connection_class, "getMetaData", 
                                                         "()Ljava/sql/DatabaseMetaData;");
        
        jobject metadata = env_->CallObjectMethod(connection_, get_metadata_method);
        if (!metadata) return false;
        
        // Get tables
        jclass metadata_class = env_->GetObjectClass(metadata);
        jmethodID get_tables_method = env_->GetMethodID(metadata_class, "getTables", 
                                                       "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[Ljava/lang/String;)Ljava/sql/ResultSet;");
        
        // Catalog in JDBC is NOT a pattern. Treat "%" as null (all catalogs)
        std::string normalized_catalog = catalog_name;
        if (normalized_catalog == "%" || normalized_catalog == "'%'") {
            normalized_catalog.clear();
        }
        jstring jcat = normalized_catalog.empty() ? nullptr : CreateJString(normalized_catalog);
        // For Datasparc/JDBC metadata, using "%" patterns tends to work more reliably than null for schema/table
        auto normalize_pattern = [this](const std::string &s) -> jstring {
            if (s.empty() || s == "%" || s == "'%'") {
                return CreateJString("%");
            }
            return CreateJString(s);
        };
        jstring jschem = normalize_pattern(schema_name);
        jstring jtable = normalize_pattern(table_name);

        // Convert comma-separated types string -> Java String[]
        jobjectArray jtypes = nullptr;
        if (!table_type.empty() && table_type != "%" && table_type != "'%'" ) {
            // Split on commas (ignoring spaces) and strip optional quotes
            std::vector<std::string> tokens;
            std::string cur;
            for (char ch : table_type) {
                if (ch == ',') {
                    if (!cur.empty()) { tokens.push_back(cur); cur.clear(); }
                } else if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
                    cur.push_back(ch);
                }
            }
            if (!cur.empty()) tokens.push_back(cur);

            // Prepare array
            jclass stringClass = env_->FindClass("java/lang/String");
            jtypes = env_->NewObjectArray((jsize)tokens.size(), stringClass, nullptr);
            for (jsize i = 0; i < (jsize)tokens.size(); ++i) {
                std::string tok = tokens[i];
                if (tok.size() >= 2 && tok.front() == '\'' && tok.back() == '\'') {
                    tok = tok.substr(1, tok.size() - 2);
                }
                jstring jtok = CreateJString(tok);
                env_->SetObjectArrayElement(jtypes, i, jtok);
                env_->DeleteLocalRef(jtok);
            }
            env_->DeleteLocalRef(stringClass);
        }

        // Normalize common ODBC/Excel type names to JDBC equivalents
        // Excel may pass 'BASE TABLE' or quoted tokens; JDBC expects TABLE/VIEW without quotes
        if (jtypes) {
            jclass stringClass = env_->FindClass("java/lang/String");
            jsize arr_len = env_->GetArrayLength(jtypes);
            for (jsize i = 0; i < arr_len; ++i) {
                jstring cur = (jstring)env_->GetObjectArrayElement(jtypes, i);
                std::string tok = cur ? JStringToString(cur) : std::string();
                if (cur) env_->DeleteLocalRef(cur);
                // strip quotes
                if (tok.size() >= 2 && tok.front() == '\'' && tok.back() == '\'') {
                    tok = tok.substr(1, tok.size() - 2);
                }
                // trim spaces
                while (!tok.empty() && (tok.front() == ' ' || tok.front() == '\t')) tok.erase(tok.begin());
                while (!tok.empty() && (tok.back() == ' ' || tok.back() == '\t')) tok.pop_back();
                // map BASE TABLE -> TABLE
                if (tok == "BASE TABLE" || tok == "'BASE TABLE'") tok = "TABLE";
                if (tok == "SYSTEM TABLE" || tok == "'SYSTEM TABLE'") {
                    // Some drivers include SYSTEM TABLE; most Excel flows don't need it. Keep as SYSTEM TABLE to let driver decide.
                    tok = "SYSTEM TABLE";
                }
                jstring replaced = CreateJString(tok);
                env_->SetObjectArrayElement(jtypes, i, replaced);
                env_->DeleteLocalRef(replaced);
            }
            env_->DeleteLocalRef(stringClass);
        }

        // Debug: log inputs to getTables
        SEGV_LOG(std::string("Calling getTables with cat=") + (normalized_catalog.empty()?"<null>":normalized_catalog) +
                 ", schem=" + (schema_name.empty()?"%":schema_name) + ", table=" + (table_name.empty()?"%":table_name));
        jobject local_rs = env_->CallObjectMethod(metadata, get_tables_method, jcat, jschem, jtable, jtypes);
        if (env_->ExceptionCheck()) {
            SEGV_LOG("JDBC getTables threw exception; clearing and retrying with broader defaults");
            DescribeAndClearJavaException();
            if (local_rs) { env_->DeleteLocalRef(local_rs); local_rs = nullptr; }
            // Retry with patterns if provided ones are too restrictive: default tableNamePattern = "%" and null types
            if (jtable) { env_->DeleteLocalRef(jtable); jtable = nullptr; }
            jtable = CreateJString("%");
            // Keep jtypes as-is; some drivers require explicit TABLE/VIEW types
            local_rs = env_->CallObjectMethod(metadata, get_tables_method, jcat, jschem, jtable, jtypes);
            if (env_->ExceptionCheck()) {
                SEGV_LOG("Second attempt to getTables failed");
                DescribeAndClearJavaException();
                local_rs = nullptr;
            }
        }
        if (jcat) env_->DeleteLocalRef(jcat);
        if (jschem) env_->DeleteLocalRef(jschem);
        if (jtable) env_->DeleteLocalRef(jtable);
        if (jtypes) env_->DeleteLocalRef(jtypes);
        if (env_->ExceptionCheck()) {
            SEGV_LOG("JDBC getTables attempt 2 (all null) threw exception");
            env_->ExceptionDescribe();
            env_->ExceptionClear();
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (!local_rs) {
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (result_set_) {
            env_->DeleteGlobalRef(result_set_);
            result_set_ = nullptr;
        }
        result_set_ = env_->NewGlobalRef(local_rs);
        env_->DeleteLocalRef(local_rs);

        // Cache metadata and column count
        jclass rs_class = env_->GetObjectClass(result_set_);
        jmethodID get_md = env_->GetMethodID(rs_class, "getMetaData", "()Ljava/sql/ResultSetMetaData;");
        env_->DeleteLocalRef(rs_class);
        jobject local_md = env_->CallObjectMethod(result_set_, get_md);
        if (local_md) {
            if (result_set_metadata_) {
                env_->DeleteGlobalRef(result_set_metadata_);
                result_set_metadata_ = nullptr;
            }
            result_set_metadata_ = env_->NewGlobalRef(local_md);
            env_->DeleteLocalRef(local_md);
            jclass md_class = env_->GetObjectClass(result_set_metadata_);
            jmethodID get_cc = env_->GetMethodID(md_class, "getColumnCount", "()I");
            column_count_ = env_->CallIntMethod(result_set_metadata_, get_cc);
            env_->DeleteLocalRef(md_class);
        } else {
            column_count_ = 0;
        }
        // Cursor positioned before first row; fetch will advance
        has_current_result_ = false;
        current_row_ = 0;
        
        env_->DeleteLocalRef(metadata);
        env_->DeleteLocalRef(metadata_class);
        env_->DeleteLocalRef(connection_class);
        
        return result_set_ != nullptr;
    } catch (...) {
        std::cerr << "Exception during table retrieval" << std::endl;
        return false;
    }
}
#else
bool JDBCBridge::GetTables(const std::string &catalog_name,
                           const std::string &schema_name,
                           const std::string &table_name,
                           const std::string &table_type) {
    return false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
bool JDBCBridge::GetColumns(const std::string& schema, const std::string& table) {
    if (!connected_ || !connection_) return false;
    if (!GetJNIEnv()) return false;
    
    try {
        // Get DatabaseMetaData
        jclass connection_class = env_->GetObjectClass(connection_);
        jmethodID get_metadata_method = env_->GetMethodID(connection_class, "getMetaData", 
                                                         "()Ljava/sql/DatabaseMetaData;");
        
        jobject metadata = env_->CallObjectMethod(connection_, get_metadata_method);
        if (!metadata) return false;
        
        // Get columns
        jclass metadata_class = env_->GetObjectClass(metadata);
        jmethodID get_columns_method = env_->GetMethodID(metadata_class, "getColumns", 
                                                        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/sql/ResultSet;");
        
        jstring schema_jstr = schema.empty() ? nullptr : CreateJString(schema);
        jstring table_jstr = CreateJString(table);
        
        jobject local_rs = env_->CallObjectMethod(metadata, get_columns_method, 
                                           nullptr, schema_jstr, table_jstr, nullptr);
        if (env_->ExceptionCheck()) {
            SEGV_LOG("JDBC getColumns threw exception");
            env_->ExceptionDescribe();
            env_->ExceptionClear();
            if (schema_jstr) env_->DeleteLocalRef(schema_jstr);
            env_->DeleteLocalRef(table_jstr);
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        
        if (schema_jstr) env_->DeleteLocalRef(schema_jstr);
        env_->DeleteLocalRef(table_jstr);
        if (!local_rs) {
            env_->DeleteLocalRef(metadata);
            env_->DeleteLocalRef(metadata_class);
            env_->DeleteLocalRef(connection_class);
            return false;
        }
        if (result_set_) {
            env_->DeleteGlobalRef(result_set_);
            result_set_ = nullptr;
        }
        result_set_ = env_->NewGlobalRef(local_rs);
        env_->DeleteLocalRef(local_rs);

        // Cache metadata and column count
        jclass rs_class = env_->GetObjectClass(result_set_);
        jmethodID get_md = env_->GetMethodID(rs_class, "getMetaData", "()Ljava/sql/ResultSetMetaData;");
        env_->DeleteLocalRef(rs_class);
        jobject local_md = env_->CallObjectMethod(result_set_, get_md);
        if (local_md) {
            if (result_set_metadata_) {
                env_->DeleteGlobalRef(result_set_metadata_);
                result_set_metadata_ = nullptr;
            }
            result_set_metadata_ = env_->NewGlobalRef(local_md);
            env_->DeleteLocalRef(local_md);
            jclass md_class = env_->GetObjectClass(result_set_metadata_);
            jmethodID get_cc = env_->GetMethodID(md_class, "getColumnCount", "()I");
            column_count_ = env_->CallIntMethod(result_set_metadata_, get_cc);
            env_->DeleteLocalRef(md_class);
        } else {
            column_count_ = 0;
        }
        // Cursor positioned before first row; fetch will advance
        has_current_result_ = false;
        current_row_ = 0;
        
        env_->DeleteLocalRef(metadata);
        env_->DeleteLocalRef(metadata_class);
        env_->DeleteLocalRef(connection_class);
        
        return result_set_ != nullptr;
    } catch (...) {
        std::cerr << "Exception during column retrieval" << std::endl;
        return false;
    }
}
#else
bool JDBCBridge::GetColumns(const std::string& schema, const std::string& table) {
    return false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
void JDBCBridge::Disconnect() {
    if (!GetJNIEnv()) {
        connected_ = false;
        return;
    }
    if (result_set_) {
        env_->DeleteGlobalRef(result_set_);
        result_set_ = nullptr;
    }
    
    if (statement_) {
        env_->DeleteGlobalRef(statement_);
        statement_ = nullptr;
    }
    
    if (connection_) {
        try {
            jclass connection_class = env_->GetObjectClass(connection_);
            jmethodID close_method = env_->GetMethodID(connection_class, "close", "()V");
            env_->CallVoidMethod(connection_, close_method);
            env_->DeleteLocalRef(connection_class);
        } catch (...) {
            // Ignore close errors
        }
        env_->DeleteGlobalRef(connection_);
        connection_ = nullptr;
    }
    
    connected_ = false;
}
#else
void JDBCBridge::Disconnect() {
    connected_ = false;
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
jstring JDBCBridge::CreateJString(const std::string& str) {
    if (!GetJNIEnv()) return nullptr;
    return env_->NewStringUTF(str.c_str());
}

std::string JDBCBridge::JStringToString(jstring jstr) {
    if (!GetJNIEnv() || !jstr) return "";
    
    const char* chars = env_->GetStringUTFChars(jstr, nullptr);
    std::string result(chars);
    env_->ReleaseStringUTFChars(jstr, chars);
    return result;
}

std::string JDBCBridge::GetResultFilePath() const {
    // Return the path to the most recent result file
    // The JDBC driver writes results to files in the format:
    // C:\Users\Administrator\.dbhawkjdbc\tmp\pc-result-set-*.txt
    
    // For now, return a placeholder - in a full implementation,
    // we would track the actual file path from the JDBC response
    return "C:\\Users\\Administrator\\.dbhawkjdbc\\tmp\\pc-result-set-latest.txt";
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
JNIEnv *JDBCBridge::GetJNIEnv() {
    if (!jvm_) {
        return nullptr;
    }
    JNIEnv *thread_env = nullptr;
    jint get_env_rc = jvm_->GetEnv(reinterpret_cast<void **>(&thread_env), JNI_VERSION_1_8);
    if (get_env_rc == JNI_OK && thread_env) {
        env_ = thread_env;
        return env_;
    }
    if (get_env_rc == JNI_EDETACHED) {
        jint attach_rc = jvm_->AttachCurrentThread(reinterpret_cast<void **>(&thread_env), nullptr);
        if (attach_rc != JNI_OK) {
            SEGV_LOG("AttachCurrentThread failed");
            return nullptr;
        }
        env_ = thread_env;
        return env_;
    }
    return nullptr;
}

void JDBCBridge::CacheResultSetMethods() {
    rs_next_method_ = nullptr;
    if (!result_set_ || !GetJNIEnv()) return;
    jclass rs_class = env_->GetObjectClass(result_set_);
    if (!rs_class) return;
    rs_next_method_ = env_->GetMethodID(rs_class, "next", "()Z");
    env_->DeleteLocalRef(rs_class);
}
#endif

#ifdef JDBC_DRIVER_AVAILABLE
// Capture current Java exception stack and message into last_error_, then clear it. Returns the captured string.
std::string JDBCBridge::DescribeAndClearJavaException() {
    if (!env_ || !env_->ExceptionCheck()) {
        return std::string();
    }
    std::string message;
    jthrowable exc = env_->ExceptionOccurred();
    env_->ExceptionClear();

    jclass throwableClass = env_->GetObjectClass(exc);
    jmethodID getMessage = env_->GetMethodID(throwableClass, "getMessage", "()Ljava/lang/String;");
    jmethodID toString = env_->GetMethodID(throwableClass, "toString", "()Ljava/lang/String;");
    jstring jmsg = nullptr;
    if (getMessage) {
        jmsg = (jstring)env_->CallObjectMethod(exc, getMessage);
    }
    if (!jmsg && toString) {
        jmsg = (jstring)env_->CallObjectMethod(exc, toString);
    }
    if (jmsg) {
        message = JStringToString(jmsg);
        env_->DeleteLocalRef(jmsg);
    }

    // Try to append first stack trace element for more context
    jmethodID getStackTrace = env_->GetMethodID(throwableClass, "getStackTrace", "()[Ljava/lang/StackTraceElement;");
    if (getStackTrace) {
        jobjectArray stack = (jobjectArray)env_->CallObjectMethod(exc, getStackTrace);
        if (stack) {
            jsize len = env_->GetArrayLength(stack);
            if (len > 0) {
                jobject ste = env_->GetObjectArrayElement(stack, 0);
                jclass steClass = env_->GetObjectClass(ste);
                jmethodID steToString = env_->GetMethodID(steClass, "toString", "()Ljava/lang/String;");
                if (steToString) {
                    jstring steStr = (jstring)env_->CallObjectMethod(ste, steToString);
                    if (steStr) {
                        std::string steMsg = JStringToString(steStr);
                        if (!steMsg.empty()) {
                            message += " | " + steMsg;
                        }
                        env_->DeleteLocalRef(steStr);
                    }
                }
                env_->DeleteLocalRef(steClass);
                env_->DeleteLocalRef(ste);
            }
            env_->DeleteLocalRef(stack);
        }
    }
    env_->DeleteLocalRef(throwableClass);
    env_->DeleteLocalRef(exc);
    if (message.empty()) message = "Java exception occurred (no message)";
    SEGV_LOG("Java exception: " + message);
    last_error_ = message;
    return message;
}
#endif

} // namespace datasparc
} // namespace com