#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {

const fs::path &source_root() {
    static const fs::path kRoot = fs::path(USERAPPS_SOURCE_ROOT);
    return kRoot;
}

const fs::path &canonical_source_root() {
    static const fs::path kRoot = fs::weakly_canonical(source_root());
    return kRoot;
}

const fs::path &unit_test_root() {
    static const fs::path kRoot = fs::path(USERAPPS_UNIT_TEST_ROOT);
    return kRoot;
}

bool path_is_within_root(const fs::path &path, const fs::path &root) {
    auto path_it = path.begin();
    auto root_it = root.begin();

    for (; root_it != root.end(); ++root_it, ++path_it) {
        if (path_it == path.end() || *path_it != *root_it) {
            return false;
        }
    }

    return true;
}

bool should_ignore_entry(const fs::directory_entry &entry) {
    std::error_code ec;
    const fs::path rel = fs::relative(entry.path(), source_root(), ec);
    if (!ec) {
        const std::string rel_text = rel.generic_string();
        if (rel_text.rfind("fuzz_test/", 0) == 0 || rel_text.rfind("unit_test/", 0) == 0) {
            return true;
        }
    }

    if (entry.is_symlink(ec) && !ec) {
        const fs::path resolved = fs::weakly_canonical(entry.path(), ec);
        if (!ec && !path_is_within_root(resolved, canonical_source_root())) {
            return true;
        }
    }

    return false;
}

std::string trim(const std::string &input) {
    const std::string ws = " \t\r\n";
    const size_t start = input.find_first_not_of(ws);
    if (start == std::string::npos) {
        return "";
    }
    const size_t end = input.find_last_not_of(ws);
    return input.substr(start, end - start + 1);
}

std::map<std::string, int> parse_summary_counts() {
    const fs::path path = unit_test_root() / "SOURCE_ANALYSIS.md";
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Unable to open analysis: " + path.string());
    }

    std::map<std::string, int> counts;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.rfind("- ", 0) != 0) {
            continue;
        }

        const size_t colon = line.rfind(':');
        if (colon == std::string::npos || colon + 1 >= line.size()) {
            continue;
        }

        const std::string key = trim(line.substr(2, colon - 2));
        const std::string value_text = trim(line.substr(colon + 1));

        bool numeric = !value_text.empty();
        for (char ch : value_text) {
            if (ch < '0' || ch > '9') {
                numeric = false;
                break;
            }
        }

        if (numeric) {
            counts[key] = std::stoi(value_text);
        }
    }

    return counts;
}

std::map<std::string, int> compute_actual_counts() {
    std::map<std::string, int> counts;

    for (const auto &entry : fs::recursive_directory_iterator(source_root())) {
        if (!entry.is_regular_file()) {
            continue;
        }

        if (should_ignore_entry(entry)) {
            continue;
        }

        const std::string rel = fs::relative(entry.path(), source_root()).generic_string();
        const std::string ext = entry.path().extension().string();
        if (ext != ".c" && ext != ".cpp" && ext != ".cc" && ext != ".py") {
            continue;
        }

        ++counts["Total source files"];
        if (ext == ".c") {
            ++counts["C files"];
        } else if (ext == ".cpp" || ext == ".cc") {
            ++counts["C++ files"];
        } else if (ext == ".py") {
            ++counts["Python files"];
        }

        if (rel.find('/') == std::string::npos) {
            ++counts["Root-level files"];
        } else if (rel.rfind("sample/", 0) == 0) {
            ++counts["sample/ files"];
        } else if (rel.rfind("src/", 0) == 0) {
            ++counts["src/ files"];
        }
    }

    return counts;
}

std::string load_analysis_text() {
    const fs::path path = unit_test_root() / "SOURCE_ANALYSIS.md";
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Unable to open analysis: " + path.string());
    }

    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

}  // namespace

TEST(SourceAnalysisTest, SummaryCountsMatchTheSourceTree) {
    const auto summary_counts = parse_summary_counts();
    const auto actual_counts = compute_actual_counts();

    ASSERT_FALSE(summary_counts.empty());

    for (const auto &pair : actual_counts) {
        SCOPED_TRACE(pair.first);
        const auto it = summary_counts.find(pair.first);
        ASSERT_NE(it, summary_counts.end()) << "Missing summary key";
        EXPECT_EQ(it->second, pair.second);
    }
}

TEST(SourceAnalysisTest, AnalysisMentionsResolvedTargetPathAndExclusions) {
    const std::string analysis_text = load_analysis_text();

    EXPECT_NE(analysis_text.find(USERAPPS_SOURCE_ROOT), std::string::npos);
    EXPECT_NE(analysis_text.find("fuzz_test"), std::string::npos);
    EXPECT_NE(analysis_text.find("unit_test"), std::string::npos);
    EXPECT_NE(analysis_text.find("main_sw/mpp/userapps"), std::string::npos);
}
