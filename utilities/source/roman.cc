#include "roman.hh"

#include <map>
#include <regex>

#include <print>

namespace flp {

size_t parse_roman(const std::string& text) {
  std::regex roman_characters("(\\b[IVXLCDM]+\\b)");

  const std::map<char, size_t> values {
    {'\0', 100000000}, // starting sentinel
    {'I', 1},
    {'V', 5},
    {'X', 10},
    {'L', 50},
    {'C', 100},
    {'D', 500},
    {'M', 1000},
  };

  size_t total{};
  size_t accumulator{};

  for (std::sregex_iterator iter(text.begin(), text.end(), roman_characters); iter != std::sregex_iterator(); ++iter) {
    char previous = '\0';

    std::println("match: {}", iter->str());

    for (const char c : iter->str()) {
      std::println("c: '{}' : {}", c, values.at(c));
      std::println("p: '{}' : {}", previous, values.at(previous));
      std::println("t: {} : {}", total, accumulator);

      if (values.at(c) > values.at(previous)) {
        std::println("{} >  {}", values.at(c), values.at(previous));

        total += values.at(c) - accumulator;
        accumulator = 0;
      } else {
        std::println("{} <= {}", values.at(c), values.at(previous));

        accumulator += values.at(c);
      }
      previous = c;
    }
  }

  std::println("end");
  std::println("t: {} a : {}", total, accumulator);

  return total + accumulator;
}

}
