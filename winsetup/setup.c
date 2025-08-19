/* Copyright 1997 - July 2008 CWI, August 2008 - 2021 MonetDB B.V.
 * All Rights Reserved. Use of this source code is governed by a MPL/2.0 license that can be found in the LICENSE file.
 */

#ifndef _CRT_SECURE_NO_DEPRECATE
#define _CRT_SECURE_NO_DEPRECATE 1
#endif

#include <windows.h>
/* indicate to sqltypes.h that windows.h has already been included and
   that it doesn't have to define Windows constants */
#define ALREADY_HAVE_WINDOWS_TYPE 1
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <inttypes.h>
#include <commdlg.h>
#include <shlobj.h>
#include <string.h>

#ifdef EXPORT
#undef EXPORT
#endif
#define EXPORT __declspec(dllexport)
#include <odbcinst.h>
#include "resource.h"

static char *driver_name = (char *)"Datasparc ODBC-JDBC Bridge";
static HINSTANCE instance;

static void ODBCLOG(const char *fmt, ...) {
	va_list ap;
	char *s = getenv("ODBCDEBUG");

	va_start(ap, fmt);
	if (s && *s) {
		FILE *f;

		f = fopen(s, "a");
		if (f) {
			vfprintf(f, fmt, ap);
			fclose(f);
		} else {
			vfprintf(stderr, fmt, ap);
		}
	}
	va_end(ap);
}

BOOL INSTAPI ConfigDriver(HWND hwnd, WORD request, LPCSTR driver, LPCSTR args, LPSTR msg, WORD msgmax, WORD *msgout) {
	(void)hwnd;
	ODBCLOG("ConfigDriver %d %s %s\n", request, driver ? driver : "(null)", args ? args : "(null)");

	if (msgout)
		*msgout = 0;
	if (msg && msgmax > 0)
		*msg = 0;
	switch (request) {
	case ODBC_INSTALL_DRIVER:
	case ODBC_REMOVE_DRIVER:
		break;
	case ODBC_CONFIG_DRIVER:
		break;
	default:
		SQLPostInstallerError(ODBC_ERROR_INVALID_REQUEST_TYPE, "Invalid request");
		return FALSE;
	}
	if (strcmp(driver, driver_name) != 0) {
		SQLPostInstallerError(ODBC_ERROR_INVALID_NAME, "Invalid driver name");
		return FALSE;
	}
	return TRUE;
}

struct odbc_data_t {
    char *dsn;
    char *description;
    char *jdbc_url;
    char *uid;
    char *pwd;
    char *driver_class;
    char *jar_path;
    char *java_home;
    HWND parent;
    WORD request;
};

static void MergeFromProfileString(const char *dsn, char **datap, const char *entry, const char *defval) {
	char buf[256];

	if (*datap != NULL) {
		return;
	}
	if (dsn == NULL || *dsn == 0) {
		*datap = strdup(defval);
		return;
	}
	if (SQLGetPrivateProfileString(dsn, entry, defval, buf, sizeof(buf), "odbc.ini") == 0)
		return;
    *datap = strdup(buf);
}

static INT_PTR CALLBACK DialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	static struct odbc_data_t *datap;
	char buf[128];
	RECT rcDlg, rcOwner;

	switch (uMsg) {
	case WM_INITDIALOG:
		ODBCLOG("DialogProc WM_INITDIALOG 0x%x 0x%x\n", (unsigned)wParam, (unsigned)lParam);

		datap = (struct odbc_data_t *)lParam;
		/* center dialog on parent */
		GetWindowRect(datap->parent, &rcOwner);
		GetWindowRect(hwndDlg, &rcDlg);
		SetWindowPos(hwndDlg, 0, rcOwner.left + (rcOwner.right - rcOwner.left - (rcDlg.right - rcDlg.left)) / 2,
		             rcOwner.top + (rcOwner.bottom - rcOwner.top - (rcDlg.bottom - rcDlg.top)) / 2, 0,
		             0, /* ignores size arguments */
		             SWP_NOSIZE | SWP_NOZORDER);

        /* fill in text fields */
        SetDlgItemText(hwndDlg, IDC_EDIT_DSN, datap->dsn ? datap->dsn : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_DESC, datap->description ? datap->description : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_JDBC_URL, datap->jdbc_url ? datap->jdbc_url : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_UID, datap->uid ? datap->uid : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_PWD, datap->pwd ? datap->pwd : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_DRIVER_CLASS, datap->driver_class ? datap->driver_class : "");
        SetDlgItemText(hwndDlg, IDC_EDIT_JAR_PATH, datap->jar_path ? datap->jar_path : "");
		if (datap->request == ODBC_ADD_DSN && datap->dsn && *datap->dsn)
			EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_DSN), FALSE);
		return TRUE;
    case WM_COMMAND:
		ODBCLOG("DialogProc WM_COMMAND 0x%x 0x%x\n", (unsigned)wParam, (unsigned)lParam);

		switch (LOWORD(wParam)) {
        case IDC_BTN_ADD_CLASSPATH: {
            char path[MAX_PATH] = {0};
            OPENFILENAMEA ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwndDlg;
            ofn.lpstrFilter = "JAR Files\0*.jar\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFile = path;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            if (GetOpenFileNameA(&ofn)) {
                char existing[MAX_PATH*2] = {0};
                GetDlgItemText(hwndDlg, IDC_EDIT_JAR_PATH, existing, sizeof(existing));
                if (existing[0] != '\0') {
                    strncat(existing, ";", sizeof(existing) - strlen(existing) - 1);
                    strncat(existing, path, sizeof(existing) - strlen(existing) - 1);
                    SetDlgItemText(hwndDlg, IDC_EDIT_JAR_PATH, existing);
                } else {
                    SetDlgItemText(hwndDlg, IDC_EDIT_JAR_PATH, path);
                }
            }
            return TRUE;
        }
        case IDC_BTN_TEST:
            /* Persist to locals and close with success to let driver attempt connection later */
            /* In this simple UI we don't perform an actual network test. */
            return TRUE;
        case IDC_BTN_HELP:
            MessageBox(hwndDlg,
                "Fill DSN, optional Description, credentials, Driver Class, select JAR(s) via Add, and paste the JDBC URL.",
                "Help", MB_OK | MB_ICONINFORMATION);
            return TRUE;
        case IDOK:
			if (datap->request != ODBC_ADD_DSN || datap->dsn == NULL || *datap->dsn == 0) {
				GetDlgItemText(hwndDlg, IDC_EDIT_DSN, buf, sizeof(buf));
				if (!SQLValidDSN(buf)) {
					MessageBox(hwndDlg, "Invalid Datasource Name", NULL, MB_ICONERROR);
					return TRUE;
				}
				if (datap->dsn)
					free(datap->dsn);
				datap->dsn = strdup(buf);
			}
            if (datap->jdbc_url) free(datap->jdbc_url);
            GetDlgItemText(hwndDlg, IDC_EDIT_JDBC_URL, buf, sizeof(buf));
            datap->jdbc_url = strdup(buf);
            if (datap->description) free(datap->description);
            GetDlgItemText(hwndDlg, IDC_EDIT_DESC, buf, sizeof(buf));
            datap->description = strdup(buf);
            if (datap->uid) free(datap->uid);
            GetDlgItemText(hwndDlg, IDC_EDIT_UID, buf, sizeof(buf));
            datap->uid = strdup(buf);
            if (datap->pwd) free(datap->pwd);
            GetDlgItemText(hwndDlg, IDC_EDIT_PWD, buf, sizeof(buf));
            datap->pwd = strdup(buf);
            if (datap->driver_class) free(datap->driver_class);
            GetDlgItemText(hwndDlg, IDC_EDIT_DRIVER_CLASS, buf, sizeof(buf));
            datap->driver_class = strdup(buf);
            if (datap->jar_path) free(datap->jar_path);
            GetDlgItemText(hwndDlg, IDC_EDIT_JAR_PATH, buf, sizeof(buf));
            datap->jar_path = strdup(buf);
            // Validate minimal required fields
            if (!datap->jdbc_url || !*datap->jdbc_url) {
                MessageBox(hwndDlg, "Connection URL is required.", "Validation", MB_ICONERROR);
                return TRUE;
            }
            if (!datap->driver_class || !*datap->driver_class) {
                MessageBox(hwndDlg, "Driver Class is required.", "Validation", MB_ICONERROR);
                return TRUE;
            }
            if (!datap->jar_path || !*datap->jar_path) {
                MessageBox(hwndDlg, "Class Path (JAR) is required.", "Validation", MB_ICONERROR);
                return TRUE;
            }
            EndDialog(hwndDlg, IDOK);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, IDCANCEL);
            return TRUE;
		}
	default:
		ODBCLOG("DialogProc 0x%x 0x%x 0x%x\n", uMsg, (unsigned)wParam, (unsigned)lParam);
		break;
	}
	return FALSE;
}

inline int strncasecmp(const char *s1, const char *s2, int n) {
	int cmp_val = 0;
	while (n != 0 && *s1 != '\0') {
		cmp_val = tolower(*s1++) - tolower(*s2++);
		if (cmp_val != 0) {
			return cmp_val;
		}
		--n;
	}
	return cmp_val;
}

BOOL INSTAPI ConfigDSN(HWND parent, WORD request, LPCSTR driver, LPCSTR attributes) {
	struct odbc_data_t data;
	char *dsn = NULL;
	BOOL rc;

	ODBCLOG("ConfigDSN %d %s %s 0x%" PRIxPTR "\n", request, driver ? driver : "(null)",
	        attributes ? attributes : "(null)", (uintptr_t)&data);

	if (strcmp(driver, driver_name) != 0) {
		SQLPostInstallerError(ODBC_ERROR_INVALID_NAME, "Invalid driver name");
		return FALSE;
	}
	switch (request) {
	case ODBC_ADD_DSN:
	case ODBC_CONFIG_DSN:
	case ODBC_REMOVE_DSN:
		break;
	default:
		SQLPostInstallerError(ODBC_ERROR_INVALID_REQUEST_TYPE, "Invalid request");
		return FALSE;
	}

    data.dsn = NULL;
    data.description = NULL;
    data.jdbc_url = NULL;
    data.uid = NULL;
    data.pwd = NULL;
    data.driver_class = NULL;
    data.jar_path = NULL;
    data.java_home = NULL;
	data.parent = parent;
	data.request = request;

	while (*attributes) {
		char *value = strchr(attributes, '=');

		if (value == NULL) {
			SQLPostInstallerError(ODBC_ERROR_INVALID_KEYWORD_VALUE, "Invalid attributes string");
			return FALSE;
		}
		value++;
        if (strncasecmp("dsn=", attributes, value - attributes) == 0) {
            dsn = value;
            data.dsn = strdup(value);
        } else if (strncasecmp("description=", attributes, value - attributes) == 0) {
            data.description = strdup(value);
        } else if (strncasecmp("database=", attributes, value - attributes) == 0) {
            /* Map DATABASE to jdbc_url only if it looks like a JDBC URL */
            if (value && (strncmp(value, "jdbc:", 5) == 0)) {
                data.jdbc_url = strdup(value);
            }
        }
		attributes = value + strlen(value) + 1;
	}

	if (request == ODBC_REMOVE_DSN) {
		if (data.dsn == NULL) {
			SQLPostInstallerError(ODBC_ERROR_INVALID_KEYWORD_VALUE, "No DSN specified");
			return FALSE;
		}
		rc = SQLRemoveDSNFromIni(data.dsn);

		goto finish;
	}

    MergeFromProfileString(data.dsn, &data.jdbc_url, "jdbc_url", "jdbc:dbhawk:https://qa.dbhawk.com/dbhawk/api/v2/jdbc?connection=MSSQL-Full");
    MergeFromProfileString(data.dsn, &data.description, "Description", "Datasparc ODBC-JDBC Bridge");
    /* If not set or previously ':memory:', apply sensible default */
    if (!data.jdbc_url || !*data.jdbc_url || strcmp(data.jdbc_url, ":memory:") == 0) {
        if (data.jdbc_url) { free(data.jdbc_url); }
        data.jdbc_url = strdup("jdbc:dbhawk:https://qa.dbhawk.com/dbhawk/api/v2/jdbc?connection=MSSQL-Full");
    }
    MergeFromProfileString(data.dsn, &data.uid, "jdbc_username", "");
    MergeFromProfileString(data.dsn, &data.pwd, "jdbc_password", "");
    MergeFromProfileString(data.dsn, &data.driver_class, "jdbc_driver_class", "com.datasparc.jdbc.driver.DBHawkJDBCDriver");
    MergeFromProfileString(data.dsn, &data.jar_path, "jdbc_jar_path", "");
    MergeFromProfileString(data.dsn, &data.java_home, "java_home", "");

    ODBCLOG("ConfigDSN values: dsn=%s jdbc_url=%s uid=%s driver_class=%s jar=%s java_home=%s\n",
            data.dsn ? data.dsn : "(null)",
            data.jdbc_url ? data.jdbc_url : "(null)",
            data.uid ? data.uid : "(null)",
            data.driver_class ? data.driver_class : "(null)",
            data.jar_path ? data.jar_path : "(null)",
            data.java_home ? data.java_home : "(null)");

	/* we're optimistic: default return value */
	rc = TRUE;

    if (parent) {
		switch (DialogBoxParam(instance, MAKEINTRESOURCE(IDD_SETUP_DIALOG), parent, DialogProc, (LPARAM)&data)) {
		case IDOK:
			break;
		default:
			rc = FALSE;
			SQLPostInstallerError(ODBC_ERROR_REQUEST_FAILED, "Error creating configuration dialog");
			/* fall through */
		case IDCANCEL:
			goto finish;
		}
	}

    if (request == ODBC_ADD_DSN || strcmp(dsn ? dsn : "", data.dsn ? data.dsn : "") != 0) {
		if (!SQLValidDSN(data.dsn)) {
			rc = FALSE;
			if (parent)
				MessageBox(parent, "Invalid Datasource Name", NULL, MB_ICONERROR);
			SQLPostInstallerError(ODBC_ERROR_INVALID_NAME, "Invalid driver name");
			goto finish;
		}
        if (dsn == NULL || strcmp(dsn, data.dsn) != 0) {
			char *drv = NULL;

			/* figure out whether the new dsn already exists */
			MergeFromProfileString(data.dsn, &drv, "driver", "");
			if (drv && *drv) {
				free(drv);
				if (parent && MessageBox(parent, "Replace existing Datasource Name?", NULL,
				                         MB_OKCANCEL | MB_ICONQUESTION) != IDOK) {
					goto finish;
				}
				ODBCLOG("ConfigDSN removing dsn %s\n", data.dsn);
				if (!SQLRemoveDSNFromIni(data.dsn)) {
					rc = FALSE;
					MessageBox(parent, "Failed to remove old Datasource Name", NULL, MB_ICONERROR);
					SQLPostInstallerError(ODBC_ERROR_REQUEST_FAILED, "Failed to remove old Datasource Name");
					goto finish;
				}
			} else if (drv)
				free(drv);
		}
		if (dsn && !SQLRemoveDSNFromIni(dsn)) {
			rc = FALSE;
			if (parent)
				MessageBox(parent, "Failed to remove old Datasource Name", NULL, MB_ICONERROR);
			SQLPostInstallerError(ODBC_ERROR_REQUEST_FAILED, "Failed to remove old Datasource Name");
			goto finish;
		}
		if (!SQLWriteDSNToIni(data.dsn, driver)) {
			rc = FALSE;
			if (parent)
				MessageBox(parent, "Failed to add new Datasource Name", NULL, MB_ICONERROR);
			SQLPostInstallerError(ODBC_ERROR_REQUEST_FAILED, "Failed to add new Datasource Name");
			goto finish;
		}
	}
    ODBCLOG("ConfigDSN writing DSN values\n");

    if (!SQLWritePrivateProfileString(data.dsn, "jdbc_url", data.jdbc_url ? data.jdbc_url : "", "odbc.ini")) {
        rc = FALSE;
        if (parent)
            MessageBox(parent, "Error writing jdbc_url", NULL, MB_ICONERROR);
        SQLPostInstallerError(ODBC_ERROR_REQUEST_FAILED, "Error writing jdbc_url");
        goto finish;
    }
    (void)SQLWritePrivateProfileString(data.dsn, "Description", data.description ? data.description : "", "odbc.ini");
    (void)SQLWritePrivateProfileString(data.dsn, "jdbc_username", data.uid ? data.uid : "", "odbc.ini");
    (void)SQLWritePrivateProfileString(data.dsn, "jdbc_password", data.pwd ? data.pwd : "", "odbc.ini");
    (void)SQLWritePrivateProfileString(data.dsn, "jdbc_driver_class", data.driver_class ? data.driver_class : "", "odbc.ini");
    (void)SQLWritePrivateProfileString(data.dsn, "jdbc_jar_path", data.jar_path ? data.jar_path : "", "odbc.ini");
    (void)SQLWritePrivateProfileString(data.dsn, "java_home", data.java_home ? data.java_home : "", "odbc.ini");

    /* For compatibility with existing tools that may show 'database' */
    (void)SQLWritePrivateProfileString(data.dsn, "database", data.jdbc_url ? data.jdbc_url : "", "odbc.ini");
    
finish:
    if (data.dsn)
		free(data.dsn);
    if (data.description) free(data.description);
    if (data.jdbc_url) free(data.jdbc_url);
    if (data.uid) free(data.uid);
    if (data.pwd) free(data.pwd);
    if (data.driver_class) free(data.driver_class);
    if (data.jar_path) free(data.jar_path);
    if (data.java_home) free(data.java_home);
	ODBCLOG("ConfigDSN returning %s\n", rc ? "TRUE" : "FALSE");
	return rc;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD reason, LPVOID reserved) {
	instance = hinstDLL;
	(void)reserved;
	ODBCLOG("DllMain %d\n", reason);

	return TRUE;
}
