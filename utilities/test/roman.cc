#include <roman.hh>

#include <catch2/catch_all.hpp>
#include <rapidcheck/catch.h>
#include <rapidcheck/gen/Predicate.h>

#include <string>
#include <vector>

#include <regex>

using namespace flp;

TEST_CASE("`Roman`::sandbox") {
  std::regex roman_characters("(\\b[IVXLCDM]+\\b)");

  SECTION("Positive") {
    const std::vector<std::string> numbers {
      "I",
      "II",
      "III",
      "IV",
      "V",
      "VI",
      "VII",
      "VIII",
      "IX",
      "X",
      "XI",
      "XII",
      "XIII",
      "XIV",
      "XV",
      "XVI",
      "XVII",
      "XVIII",
      "XIX",
      "XX",
    };

    for (const auto& number : numbers) {
      size_t match_count{};

      for (std::sregex_iterator iter(number.begin(), number.end(), roman_characters); iter != std::sregex_iterator(); ++iter) {
        ++match_count;
        const auto match = iter->str();
        CHECK(match == number);
      }

      CAPTURE(number);
      CHECK(match_count == 1);
    }
  }

  SECTION("Negative") {
    const std::vector<std::string> numbers {
      "RI",
      "IR",
      "RIR",

      "RII",
      "IRI",
      "IIR",
      "RIRIR",

      "RIII",
      "IRII",
      "IIRI",
      "IIIR",
      "RIRIRIR",

      "RIV",
      "IRV",
      "IVR",
      "RIRVR",

      "RV",
      "VR",
      "RVR",

      "RVI",
      "VRI",
      "VIR",
      "RVRIR",

      "RVII",
      "VRII",
      "VIRI",
      "VIIR",

      "RVIII",
      "VRIII",
      "VIRII",
      "VIIRI",
      "VIIIR",

      // "IX",
      // "X",
      // "XI",
      // "XII",
      // "XIII",
      // "XIV",
      // "XV",
      // "XVI",
      // "XVII",
      // "XVIII",
      // "XIX",
      // "XX",
    };

    for (const auto& number : numbers) {
      size_t match_count{};

      for (std::sregex_iterator iter(number.begin(), number.end(), roman_characters); iter != std::sregex_iterator(); ++iter) {
        ++match_count;
      }

      CAPTURE(number);
      CHECK(match_count == 0);
    }
  }
}

TEST_CASE("`Roman`") {
  // rc::prop("", [] {
  // });

  const std::vector<std::string> numbers {
    "I",
    "II",
    "III",
    "IV",
    "V",
    "VI",
    "VII",
    "VIII",
    "IX",
    "X",
    "XI",
    "XII",
    "XIII",
    "XIV",
    "XV",
    "XVI",
    "XVII",
    "XVIII",
    "XIX",
    "XX",
  };

  for (size_t i{1}; const auto& number : numbers) {
    CAPTURE(number);
    CHECK(parse_roman(number) == i++);
  }
}
