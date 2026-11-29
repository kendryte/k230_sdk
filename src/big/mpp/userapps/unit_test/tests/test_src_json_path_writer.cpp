#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

extern "C" {
#include "common_error.h"
#include "json_path.h"
#include "json_value.h"
#include "json_writer.h"
}

namespace fs = std::filesystem;

TEST(JsonPathTest, CanCreateAndRetrieveNestedObjectAndArrayPath) {
    TJsonValue_t *root = nullptr;
    ASSERT_EQ(TJsonValue_createNull(&root), RET_SUCCESS);

    TJsonValue_t *leaf = nullptr;
    ASSERT_EQ(TJsonPath(root, "database/compand/expand/table/0/x", &leaf), RET_SUCCESS);
    ASSERT_NE(leaf, nullptr);
    ASSERT_EQ(TJsonValue_assignAsInteger(leaf, 42), RET_SUCCESS);

    TJsonValue_t *same_leaf = nullptr;
    ASSERT_EQ(TJsonPath(root, "database/compand/expand/table/0/x", &same_leaf), RET_SUCCESS);
    ASSERT_NE(same_leaf, nullptr);
    EXPECT_EQ(TJsonValue_asInteger(same_leaf), 42);

    TJsonValue_t *second_leaf = nullptr;
    ASSERT_EQ(TJsonPath(root, "database/compand/expand/table/1/x", &second_leaf), RET_SUCCESS);
    ASSERT_NE(second_leaf, nullptr);
    ASSERT_EQ(TJsonValue_assignAsInteger(second_leaf, 99), RET_SUCCESS);

    TJsonValue_t *table = nullptr;
    ASSERT_EQ(TJsonPath(root, "database/compand/expand/table", &table), RET_SUCCESS);
    ASSERT_NE(table, nullptr);
    EXPECT_EQ(TJsonValue_size(table), 2U);

    EXPECT_EQ(TJsonValue_delete(&root), RET_SUCCESS);
}

TEST(JsonWriterTest, StringifyAndSaveProduceExpectedStructuredOutput) {
    TJsonValue_t *root = nullptr;
    ASSERT_EQ(TJsonValue_createNull(&root), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addStringToObject(root, "sensor", "imx335"), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addFloatToObject(root, "gain", 1.5), RET_SUCCESS);

    TJsonValue_t *channels = TJsonValue_member(root, "channels");
    ASSERT_NE(channels, nullptr);
    ASSERT_EQ(TJsonValue_addIntegerToArray(channels, 0), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addIntegerToArray(channels, 1), RET_SUCCESS);

    TJsonWriterOpenParam_t open_param = {};
    open_param.decimals = 4;
    open_param.elementNumberPerLine = 1;
    std::snprintf(open_param.indent, sizeof(open_param.indent), "%s", "  ");

    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    char *text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, root, &text), RET_SUCCESS);
    ASSERT_NE(text, nullptr);

    const std::string output(text);
    EXPECT_NE(output.find("\"sensor\": \"imx335\""), std::string::npos);
    EXPECT_NE(output.find("\"gain\": 1.5"), std::string::npos);
    EXPECT_NE(output.find("\"channels\": ["), std::string::npos);

    const fs::path path = fs::temp_directory_path() / "userapps_unit_test_json_writer.json";
    ASSERT_EQ(TJsonWriter_save(writer, root, path.c_str()), RET_SUCCESS);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);

    std::ifstream in(path);
    ASSERT_TRUE(in.is_open());
    const std::string file_text((std::istreambuf_iterator<char>(in)),
                                std::istreambuf_iterator<char>());
    EXPECT_NE(file_text.find("\"sensor\": \"imx335\""), std::string::npos);

    std::free(text);
    EXPECT_EQ(TJsonValue_delete(&root), RET_SUCCESS);

    std::error_code ec;
    fs::remove(path, ec);
}
