#include "connect.hpp"
#include "sparcdb/main/db_instance_cache.hpp"
#include "debug_segv.hpp"
#include "sparcdb/common/virtual_file_system.hpp"
#include "jdbc_bridge.hpp"
#include <iostream>
#include <fstream>
#include <utility>
#include <cstdlib>

#if WIN32
#include <windows.h>
#endif

using namespace sparcdb;

//! The database instance cache, used so that multiple connections to the same file point to the same database object
DBInstanceCache instance_cache;

const std::vector<std::string> Connect::IGNORE_KEYS = {
    "driver",             // can be used by any client connecting without DSN
    "trusted_connection", // set by Power Query Connector by MotherSparc
    // Note: uid and pwd removed from ignore list so we can use them for JDBC authentication
};

bool Connect::SetSuccessWithInfo(SQLRETURN ret) {
	if (!SQL_SUCCEEDED(ret)) {
		return false;
	}
	if (ret == SQL_SUCCESS_WITH_INFO) {
		success_with_info = true;
	}
	return true;
}

SQLRETURN Connect::FindMatchingKey(const std::string &input, string &key) {
	if (seen_config_options.find(input) != seen_config_options.end()) {
		key = input;
		return SQL_SUCCESS;
	}

	auto config_names = DBConfig::GetOptionNames();

	// If the input doesn't match a keyname, find a similar keyname
	auto msg = StringUtil::CandidatesErrorMessage(config_names, input, "Did you mean: ");
	return SetDiagnosticRecord(dbc, SQL_SUCCESS_WITH_INFO, "SQLDriverConnect",
	                           "Invalid keyword: '" + input + "'. " + msg, SQLStateType::ST_01S09, "");
}

SQLRETURN Connect::FindKeyValPair(const std::string &row) {
	string key;

	size_t val_pos = row.find(KEY_VAL_DEL);
	if (val_pos == std::string::npos) {
		// an equal '=' char must be present (syntax error)
		return (SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect", "Invalid connection string",
		                            SQLStateType::ST_HY000, ""));
	}

	std::string key_candidate = StringUtil::Lower(row.substr(0, val_pos));

	// Check if the key can be ignored
	if (std::find(IGNORE_KEYS.begin(), IGNORE_KEYS.end(), key_candidate) != IGNORE_KEYS.end()) {
		return SQL_SUCCESS;
	}

	SQLRETURN ret = FindMatchingKey(key_candidate, key);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	config_map[key] = row.substr(val_pos + 1);
	seen_config_options[key] = true;
	return SQL_SUCCESS;
}

SQLRETURN Connect::ParseInputStr() {
	size_t row_pos;
	std::string row;

	if (input_str.empty()) {
		return SQL_SUCCESS;
	}

	while ((row_pos = input_str.find(ROW_DEL)) != std::string::npos) {
		row = input_str.substr(0, row_pos);
		SQLRETURN ret = FindKeyValPair(row);
		if (!SetSuccessWithInfo(ret)) {
			return ret;
		}
		input_str.erase(0, row_pos + 1);
	}

	if (!input_str.empty()) {
		SQLRETURN ret = FindKeyValPair(input_str);
		if (!SetSuccessWithInfo(ret)) {
			return ret;
		}
	}

	// Extract the DSN from the config map as it is needed to read from the .odbc.ini file
	dbc->dsn = seen_config_options["dsn"] ? config_map["dsn"].ToString() : "";

	return GetSuccessWithInfo() ? SQL_SUCCESS_WITH_INFO : SQL_SUCCESS;
}

SQLRETURN Connect::ReadFromIniFile() {
#if defined ODBC_LINK_ODBCINST || defined WIN32
    // logging removed
	
	if (dbc->dsn.empty()) {
        // logging removed
		return SQL_SUCCESS;
	}

	auto converted_dsn = OdbcUtils::ConvertStringToLPCSTR(dbc->dsn);
	
    // logging removed
	
	for (auto &key_pair : seen_config_options) {
		// if the key has already been set, skip it
		if (key_pair.second) {
			continue;
		}
		const idx_t max_val_len = 256;
		char char_val[max_val_len];
		auto converted_key = key_pair.first.c_str();
		int read_size = SQLGetPrivateProfileString(converted_dsn, converted_key, "", char_val, max_val_len, "odbc.ini");
		
        // logging removed
		
		if (read_size == 0) {
			continue;
		} else if (read_size < 0) {
			return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect", "Error reading from .odbc.ini",
			                           SQLStateType::ST_01S09, "");
		}
		config_map[key_pair.first] = std::string(char_val);
		seen_config_options[key_pair.first] = true;
	}
#endif
	return SQL_SUCCESS;
}

static void NormalizeWindowsPathSeparators(case_insensitive_map_t<sparcdb::Value> &config_map,
                                           const std::string &option_name) {
	auto it = config_map.find(option_name);
	if (it == config_map.end()) {
		return;
	}
	auto value_str = it->second.GetValue<std::string>();
	auto value_str_norm = sparcdb::StringUtil::Replace(value_str, "\\", "/");
	config_map.erase(option_name);
	config_map.emplace(option_name, std::move(value_str_norm));
}

SQLRETURN Connect::SetConnection() {
#if defined ODBC_LINK_ODBCINST || defined WIN32
	ReadFromIniFile();
#endif
	
    // Get JDBC connection parameters from connection string or DSN
    std::string jdbc_url;
    std::string username;
    std::string password;
    std::string jdbc_driver_class;
    std::string jdbc_jar_path;
    std::string java_home_path;

    // Priority 1: explicit key=value pairs in connection string
    if (seen_config_options["jdbc_url"]) jdbc_url = config_map["jdbc_url"].ToString();
    if (seen_config_options["uid"]) username = config_map["uid"].ToString();
    if (seen_config_options["pwd"]) password = config_map["pwd"].ToString();
    if (seen_config_options["jdbc_driver_class"]) jdbc_driver_class = config_map["jdbc_driver_class"].ToString();
    if (seen_config_options["jdbc_jar_path"]) jdbc_jar_path = config_map["jdbc_jar_path"].ToString();
    if (seen_config_options["java_home"]) java_home_path = config_map["java_home"].ToString();

    // Priority 2: DSN values (ReadFromIniFile filled seen_config_options)
    auto get_if_empty = [&](std::string &out, const char *key) {
        if (!out.empty()) return;
        auto it = config_map.find(key);
        if (it != config_map.end()) out = it->second.ToString();
    };
    get_if_empty(jdbc_url, "jdbc_url");
    get_if_empty(username, "jdbc_username");
    get_if_empty(password, "jdbc_password");
    get_if_empty(jdbc_driver_class, "jdbc_driver_class");
    get_if_empty(jdbc_jar_path, "jdbc_jar_path");
    get_if_empty(java_home_path, "java_home");

    // Fallbacks – do NOT hardcode secrets or URLs. Only accept values from connection string or DSN.
    // Allow 'database' to contain a JDBC URL as an alternative source.
    if (jdbc_url.empty()) {
        if (seen_config_options["database"]) {
            auto dbval = config_map["database"].ToString();
            if (dbval.find("jdbc:") != std::string::npos) {
                jdbc_url = dbval;
            }
        }
    }

    // Try environment variable for JAVA_HOME if DSN/connection string did not specify it
    if (java_home_path.empty()) {
        const char *java_home_env = std::getenv("JAVA_HOME");
        if (java_home_env && *java_home_env) {
            java_home_path = java_home_env;
        } else {
            const char *jdk_home_env = std::getenv("JDK_HOME");
            if (jdk_home_env && *jdk_home_env) {
                java_home_path = jdk_home_env;
            }
        }
    }

    // Validate required settings
    if (jdbc_url.empty()) {
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect",
                                   "Missing required setting: jdbc_url. Provide it in the connection string or DSN.",
                                   SQLStateType::ST_08001, dbc->GetDataSourceName());
    }
    if (jdbc_driver_class.empty()) {
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect",
                                   "Missing required setting: jdbc_driver_class. Provide it in the connection string or DSN.",
                                   SQLStateType::ST_08001, dbc->GetDataSourceName());
    }
    if (jdbc_jar_path.empty()) {
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect",
                                   "Missing required setting: jdbc_jar_path. Provide the full path to the JDBC driver JAR.",
                                   SQLStateType::ST_08001, dbc->GetDataSourceName());
    }
    if (java_home_path.empty()) {
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect",
                                   "Missing required setting: java_home. Set it in DSN/connection string or JAVA_HOME env.",
                                   SQLStateType::ST_08001, dbc->GetDataSourceName());
    }
	
	// Initialize SIGSEGV debugging
	segv_debug::SegvLogger::Initialize();
    // segv logs removed
	

	
	dbc->SetDatabaseName(jdbc_url);

    // Initialize JDBC bridge
    auto jdbc_bridge = std::make_unique<com::datasparc::JDBCBridge>();
    
    // Initialize JDBC bridge
    // segv logs removed
    if (!jdbc_bridge->Initialize(jdbc_jar_path, java_home_path, jdbc_driver_class)) {
        // segv logs removed
        std::string err = "Failed to initialize JDBC bridge";
        if (!jdbc_bridge->LastError().empty()) err += ": " + jdbc_bridge->LastError();
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect", err, SQLStateType::ST_IM003, "");
	}
	

	
	// For Excel compatibility, return success immediately if JDBC connection works
	// This prevents Excel from timing out
    // segv logs removed
    if (!jdbc_bridge->Connect(jdbc_url, username, password)) {
        // segv logs removed
        std::string err = "Failed to connect to Datasparc JDBC backend";
        if (!jdbc_bridge->LastError().empty()) err += ": " + jdbc_bridge->LastError();
        return SetDiagnosticRecord(dbc, SQL_ERROR, "SQLDriverConnect", err, SQLStateType::ST_08001, dbc->GetDataSourceName());
	}
    // Log database (catalog) list immediately after successful connection for early visibility in logs
    jdbc_bridge->LogCatalogs();

    // Store JDBC bridge in connection handle
    dbc->jdbc_bridge = std::move(jdbc_bridge);

    // Pure JDBC mode: do not create a SparcDB fallback connection
	return SQL_SUCCESS;
}

Connect::Connect(OdbcHandleDbc *dbc_p, string input_str_p) : dbc(dbc_p), input_str(std::move(input_str_p)) {
	// Get all the config options
	auto config_options = DBConfig::GetOptionNames();
	for (auto &option : config_options) {
		// They are all set to false as they haven't been set yet
		seen_config_options[option] = false;
	}
	seen_config_options["dsn"] = false;
	seen_config_options["database"] = false;
	seen_config_options["uid"] = false;
	seen_config_options["pwd"] = false;
    // JDBC-specific options for DSN/connection string
    seen_config_options["jdbc_url"] = false;
    seen_config_options["jdbc_username"] = false;
    seen_config_options["jdbc_password"] = false;
    seen_config_options["jdbc_driver_class"] = false;
    seen_config_options["jdbc_jar_path"] = false;
    seen_config_options["java_home"] = false;

	// Required for settings like 'allowed_directories' that use
	// file separator when checking the property value.
	config.file_system = sparcdb::make_uniq<sparcdb::VirtualFileSystem>();
}
