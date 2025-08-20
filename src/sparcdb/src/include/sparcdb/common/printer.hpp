//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/printer.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/string_util.hpp"

namespace sparcdb {

enum class OutputStream : uint8_t { STREAM_STDOUT = 1, STREAM_STDERR = 2 };

typedef void (*line_printer_f)(OutputStream stream, const string &str);

//! Printer is a static class that allows printing to logs or stdout/stderr
class Printer {
public:
	//! Print the object to the stream
	SPARCDB_API static void Print(OutputStream stream, const string &str);
	//! Print the object to stderr
	SPARCDB_API static void Print(const string &str);
	//! Print the formatted object to the stream
	template <typename... ARGS>
	static void PrintF(OutputStream stream, const string &str, ARGS... params) {
		Printer::Print(stream, StringUtil::Format(str, params...));
	}
	//! Print the formatted object to stderr
	template <typename... ARGS>
	static void PrintF(const string &str, ARGS... params) {
		Printer::PrintF(OutputStream::STREAM_STDERR, str, std::forward<ARGS>(params)...);
	}
	//! Directly prints the string to stdout without a newline
	SPARCDB_API static void RawPrint(OutputStream stream, const string &str);
	//! Flush an output stream
	SPARCDB_API static void Flush(OutputStream stream);
	//! Whether or not we are printing to a terminal
	SPARCDB_API static bool IsTerminal(OutputStream stream);
	//! The terminal width
	SPARCDB_API static idx_t TerminalWidth();

	// hook to allow capturing the output and routing it somewhere else / reformat it};
	static line_printer_f line_printer;

private:
	static void DefaultLinePrint(OutputStream stream, const string &str);
};
} // namespace sparcdb
