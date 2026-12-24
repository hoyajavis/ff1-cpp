#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <vector>
#include "data/game_data_utils.hpp"
#include "data/game_types.hpp"
#include "ui/font.hpp"

using namespace ff1;

int main() {
    std::cout << "==========================================================\n";
    std::cout << "FF1 NES C++ Port - Magic Shop UI & Text Layout Verification\n";
    std::cout << "==========================================================\n";

    // Test 1: Word-Wrapping Engine Tests
    std::cout << "Running Test 1: Word-wrapping engine correctness...\n";
    {
        std::string sample = "Raises caster Absorb by 8.";
        auto lines = data_utils::wrap_text(sample, 14);
        FF1_ASSERT(lines.size() == 2);
        FF1_ASSERT(lines[0] == "Raises caster");
        FF1_ASSERT(lines[1] == "Absorb by 8.");
        for (const auto& l : lines) {
            FF1_ASSERT(l.length() <= 14);
        }

        // Test with empty string
        auto empty_lines = data_utils::wrap_text("", 14);
        FF1_ASSERT(empty_lines.empty());

        // Test with long single word
        auto long_word_lines = data_utils::wrap_text("SUPERLONGWORDEXCEEDINGFOURTEEN", 14);
        FF1_ASSERT(!long_word_lines.empty());
        for (const auto& l : long_word_lines) {
            FF1_ASSERT(l.length() <= 14);
        }
        std::cout << "  -> SUCCESS: Word-wrapping engine respects word boundaries and max widths.\n";
    }

    // Test 2: Verify all 64 spell descriptions and target badges for Magic Shop UI (<= 14 chars)
    std::cout << "Running Test 2: Validating all 64 spell descriptions & targets...\n";
    {
        for (uint8_t sid = 0; sid < 64; ++sid) {
            std::string name = data_utils::get_spell_name(sid);
            std::string target = "[" + data_utils::get_spell_target_str(sid) + "]";
            std::string desc = data_utils::get_spell_description(sid);

            // Target badge must fit on row 11 (<= 14 chars)
            if (target.length() > 14) {
                std::cerr << "FAILED: Target for spell #" << (int)sid << " (" << name << ") exceeds 14 chars: " << target << "\n";
                FF1_ASSERT(target.length() <= 14);
            }

            // Word-wrapped description lines must each be <= 14 chars and total lines <= 3
            auto desc_lines = data_utils::wrap_text(desc, 14);
            if (desc_lines.size() > 3) {
                std::cerr << "FAILED: Description for spell #" << (int)sid << " (" << name << ") exceeds 3 lines (" << desc_lines.size() << " lines):\n";
                for (size_t i = 0; i < desc_lines.size(); ++i) {
                    std::cerr << "   Line " << i << ": \"" << desc_lines[i] << "\" (" << desc_lines[i].length() << " chars)\n";
                }
                FF1_ASSERT(desc_lines.size() <= 3);
            }

            for (size_t i = 0; i < desc_lines.size(); ++i) {
                if (desc_lines[i].length() > 14) {
                    std::cerr << "FAILED: Spell #" << (int)sid << " line " << i << " exceeds 14 chars: \"" << desc_lines[i] << "\"\n";
                    FF1_ASSERT(desc_lines[i].length() <= 14);
                }
            }
        }
        std::cout << "  -> SUCCESS: All 64 spell descriptions fit within 3 lines of <= 14 chars.\n";
    }

    // Test 3: Class Eligibility string validation (<= 14 chars, accurate class codes)
    std::cout << "Running Test 3: Class eligibility formatting and promoted classes...\n";
    {
        for (uint8_t sid = 0; sid < 64; ++sid) {
            std::string elig = data_utils::get_spell_eligible_classes_str(sid);
            FF1_ASSERT(!elig.empty());
            FF1_ASSERT(elig != "--");
            if (elig.length() > 14) {
                std::cerr << "FAILED: Eligibility string for spell #" << (int)sid << " exceeds 14 chars: \"" << elig << "\"\n";
                FF1_ASSERT(elig.length() <= 14);
            }
        }

        // Specific spell checks
        // CURE (sid=0): WM, RM, KN
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(0) == "WM  RM  KN");

        // HARM (sid=1): WM ONLY
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(1) == "WM ONLY");

        // FOG (sid=2): WM, RM, KN
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(2) == "WM  RM  KN");

        // RUSE (sid=3): WM, RM, KN
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(3) == "WM  RM  KN");

        // FIRE (sid=4): BM, RM, NJ
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(4) == "BM  RM  NJ");

        // LIT3 (sid=44, Tier 6 Black): BM and RW (Red Wizard only, Red Mage cannot)
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(44) == "BM  RW");

        // LIF2 (sid=56, Tier 8 White): WW only
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(56) == "WW ONLY");

        // NUKE (sid=60, Tier 8 Black): BW only
        FF1_ASSERT(data_utils::get_spell_eligible_classes_str(60) == "BW ONLY");

        std::cout << "  -> SUCCESS: Class eligibility strings verified including promoted classes (WW, BW, RW).\n";
    }

    std::cout << "==========================================================\n";
    std::cout << "ALL MAGIC SHOP UI TESTS PASSED (100%)!\n";
    std::cout << "==========================================================\n";
    return 0;
}
