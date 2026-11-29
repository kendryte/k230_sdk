#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct CatalogEntry {
    std::string rel_path;
    std::string language;
    std::string area;
    std::string suggestion;
    std::string priority;
};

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

std::string strip_backticks(const std::string &input) {
    if (input.size() >= 2 && input.front() == '`' && input.back() == '`') {
        return input.substr(1, input.size() - 2);
    }
    return input;
}

std::vector<std::string> split_pipe_columns(const std::string &line) {
    std::vector<std::string> columns;
    std::string current;
    for (char ch : line) {
        if (ch == '|') {
            columns.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    columns.push_back(current);
    return columns;
}

std::string expected_language_for_path(const std::string &rel_path) {
    if (rel_path.size() >= 2 && rel_path.substr(rel_path.size() - 2) == ".c") {
        return "C";
    }
    if ((rel_path.size() >= 4 && rel_path.substr(rel_path.size() - 4) == ".cpp") ||
        (rel_path.size() >= 3 && rel_path.substr(rel_path.size() - 3) == ".cc")) {
        return "C++";
    }
    if (rel_path.size() >= 3 && rel_path.substr(rel_path.size() - 3) == ".py") {
        return "Python";
    }
    return "Unknown";
}

std::vector<CatalogEntry> load_catalog() {
    const fs::path path = unit_test_root() / "ALL_SOURCE_UNIT_TEST_SUGGESTIONS.md";
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Unable to open catalog: " + path.string());
    }

    std::vector<CatalogEntry> entries;
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("| `", 0) != 0) {
            continue;
        }

        const auto columns = split_pipe_columns(line);
        if (columns.size() < 6) {
            continue;
        }

        CatalogEntry entry;
        entry.rel_path = strip_backticks(trim(columns[1]));
        entry.language = trim(columns[2]);
        entry.area = trim(columns[3]);
        entry.suggestion = trim(columns[4]);
        entry.priority = trim(columns[5]);

        if (!entry.rel_path.empty()) {
            entries.push_back(entry);
        }
    }

    return entries;
}

std::set<std::string> enumerate_actual_sources() {
    std::set<std::string> actual_sources;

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

        actual_sources.insert(rel);
    }

    return actual_sources;
}

std::string summarize_paths(const std::vector<std::string> &paths) {
    std::ostringstream out;
    const size_t limit = std::min<size_t>(paths.size(), 20);
    for (size_t i = 0; i < limit; ++i) {
        out << "\n  - " << paths[i];
    }
    if (paths.size() > limit) {
        out << "\n  ... (" << (paths.size() - limit) << " more)";
    }
    return out.str();
}

}  // namespace

TEST(SourceCatalogTest, CatalogCoversExactlyTheActualSourceSet) {
    const auto catalog_entries = load_catalog();
    ASSERT_FALSE(catalog_entries.empty());

    std::set<std::string> catalog_paths;
    for (const auto &entry : catalog_entries) {
        catalog_paths.insert(entry.rel_path);
    }

    const auto actual_sources = enumerate_actual_sources();

    std::vector<std::string> missing_from_catalog;
    std::vector<std::string> stale_catalog_entries;

    for (const auto &rel_path : actual_sources) {
        if (catalog_paths.find(rel_path) == catalog_paths.end()) {
            missing_from_catalog.push_back(rel_path);
        }
    }

    for (const auto &rel_path : catalog_paths) {
        if (actual_sources.find(rel_path) == actual_sources.end()) {
            stale_catalog_entries.push_back(rel_path);
        }
    }

    EXPECT_TRUE(missing_from_catalog.empty())
        << "Actual source files missing from catalog:" << summarize_paths(missing_from_catalog);
    EXPECT_TRUE(stale_catalog_entries.empty())
        << "Catalog entries not present in source tree:" << summarize_paths(stale_catalog_entries);
}

TEST(SourceCatalogTest, CatalogMetadataIsPresentAndConsistent) {
    const auto catalog_entries = load_catalog();
    ASSERT_FALSE(catalog_entries.empty());

    std::set<std::string> seen;
    for (const auto &entry : catalog_entries) {
        SCOPED_TRACE(entry.rel_path);

        EXPECT_TRUE(seen.insert(entry.rel_path).second) << "Duplicate catalog entry";
        EXPECT_FALSE(entry.area.empty());
        EXPECT_FALSE(entry.suggestion.empty());
        EXPECT_TRUE(entry.priority == "High" || entry.priority == "Medium" || entry.priority == "Low")
            << "Unexpected priority: " << entry.priority;
        EXPECT_EQ(entry.language, expected_language_for_path(entry.rel_path));
    }
}

TEST(SourceCatalogTest, CatalogEntriesPointToReadableFilesAndHonorExclusions) {
    const auto catalog_entries = load_catalog();
    ASSERT_FALSE(catalog_entries.empty());

    for (const auto &entry : catalog_entries) {
        SCOPED_TRACE(entry.rel_path);

        EXPECT_EQ(entry.rel_path.find("fuzz_test/"), std::string::npos);
        EXPECT_EQ(entry.rel_path.find("unit_test/"), std::string::npos);

        const fs::path full_path = source_root() / entry.rel_path;
        ASSERT_TRUE(fs::exists(full_path));
        ASSERT_TRUE(fs::is_regular_file(full_path));

        std::ifstream in(full_path);
        ASSERT_TRUE(in.is_open());
    }
}
