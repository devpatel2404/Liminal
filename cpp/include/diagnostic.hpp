#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using std::string;
using std::string_view;
using std::vector;

namespace LiminalDiagnostic {

namespace ansi {

inline constexpr string_view black = "\x1b[30m";
inline constexpr string_view red = "\x1b[31m";
inline constexpr string_view green = "\x1b[32m";
inline constexpr string_view yellow = "\x1b[33m";
inline constexpr string_view blue = "\x1b[34m";
inline constexpr string_view magenta = "\x1b[35m";
inline constexpr string_view cyan = "\x1b[36m";
inline constexpr string_view white = "\x1b[37m";

inline constexpr string_view bright_black = "\x1b[90m";
inline constexpr string_view bright_red = "\x1b[91m";
inline constexpr string_view bright_green = "\x1b[92m";
inline constexpr string_view bright_yellow = "\x1b[93m";
inline constexpr string_view bright_blue = "\x1b[94m";
inline constexpr string_view bright_magenta = "\x1b[95m";
inline constexpr string_view bright_cyan = "\x1b[96m";
inline constexpr string_view bright_white = "\x1b[97m";

inline constexpr string_view bold = "\x1b[1m";
inline constexpr string_view underline = "\x1b[4m";
inline constexpr string_view reset = "\x1b[0m";

} // namespace ansi

enum class Severity : uint8_t { warning, error, note };

enum class StaticCode : uint8_t {
  redefinition,
};

struct Span {
  uint32_t start = 0;
  uint32_t end = 0;
  std::optional<string> label;
};

class Element {
public:
  Severity severity = Severity::error;
  std::optional<StaticCode> code;
  string message;
  uint32_t line = 0;
  Span primary{};
  std::optional<Span> secondary;

  // add formatters
  void make_redefinition(Span new_def, Span prev_def);

  void make_type_mismatch(Span mismatch, string type_1, string type_2);
  // more of these
};

class Diagnostic {
public:
  Diagnostic(string filename) : file_name(filename) {}

  void add(Element elem) {
    if (elem.severity == Severity::warning) {
      warnings++;
    } else {
      errors++;
    }
    elements.push_back(std::move(elem));
  }

  void add_incipt(uint32_t incipit) { incipits.push_back(incipit); }

  void add_line(string s) { lines.push_back(s); }

private:
  string file_name;
  vector<string_view> lines;
  string source;
  vector<uint32_t> incipits;
  vector<Element> elements;
  uint32_t warnings = 0;
  uint32_t errors = 0;

  bool has_errors() const noexcept { return errors > 0; }

  // all single line
  void print_messages();

  string get_line_by_idx(uint32_t idx, string lws);

  string make_pointer(uint32_t line_digits, uint32_t col, string lws);

  uint32_t line_digits(uint32_t line);
};

// have something to format messages
// have function to print messages

} // namespace LiminalDiagnostic
