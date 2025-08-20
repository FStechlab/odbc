//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/winapi.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#ifndef SPARCDB_API
#if defined(_WIN32) && !defined(__MINGW32__)
#ifdef SPARCDB_STATIC_BUILD
#define SPARCDB_API
#else
#if defined(SPARCDB_BUILD_LIBRARY) && !defined(SPARCDB_BUILD_LOADABLE_EXTENSION)
#define SPARCDB_API __declspec(dllexport)
#else
#define SPARCDB_API __declspec(dllimport)
#endif
#endif
#else
#define SPARCDB_API
#endif
#endif

#ifndef SPARCDB_EXTENSION_API
#ifdef _WIN32
#ifdef SPARCDB_STATIC_BUILD
#define SPARCDB_EXTENSION_API
#else
#ifdef SPARCDB_BUILD_LOADABLE_EXTENSION
#define SPARCDB_EXTENSION_API __declspec(dllexport)
#else
#define SPARCDB_EXTENSION_API
#endif
#endif
#else
#define SPARCDB_EXTENSION_API __attribute__((visibility("default")))
#endif
#endif
