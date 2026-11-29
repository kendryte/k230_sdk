#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

extern "C" {
#include "common_error.h"
#include "json_reader.h"
#include "json_utility.h"
#include "json_value.h"
}

namespace fs = std::filesystem;

TEST(JsonUtilityTest, VerifyAndCountHandleNestedJsonText) {
    const std::string json = R"({"items":[1,2,{"name":"cam"}]})";
    size_t size = 0;

    ASSERT_EQ(TJsonUtility_verify(json.data(), json.data() + json.size()), RET_SUCCESS);
    ASSERT_EQ(TJsonUtility_size(json.data() + 1, json.data() + json.size() - 1, &size), RET_SUCCESS);
    EXPECT_EQ(size, 1U);
}

TEST(JsonValueTest, ObjectAndArrayMutationSupportDeepCloneAndRemoval) {
    TJsonValue_t *root = nullptr;
    ASSERT_EQ(TJsonValue_createNull(&root), RET_SUCCESS);
    ASSERT_NE(root, nullptr);

    ASSERT_EQ(TJsonValue_addIntegerToObject(root, "width", 1920), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addStringToObject(root, "name", "sensor"), RET_SUCCESS);

    TJsonValue_t *modes = TJsonValue_member(root, "modes");
    ASSERT_NE(modes, nullptr);
    ASSERT_EQ(TJsonValue_addStringToArray(modes, "linear"), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addStringToArray(modes, "hdr"), RET_SUCCESS);

    TJsonValue_t *clone = nullptr;
    ASSERT_EQ(TJsonValue_clone(root, &clone), RET_SUCCESS);
    ASSERT_NE(clone, nullptr);

    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(clone, "width")), 1920);
    EXPECT_STREQ(TJsonValue_asString(TJsonValue_item(modes, 0)), "linear");

    ASSERT_EQ(TJsonValue_removeMemberFromObject(root, "name"), RET_SUCCESS);
    EXPECT_EQ(TJsonValue_removeElementFromArray(modes, 0), RET_SUCCESS);
    EXPECT_EQ(TJsonValue_size(modes), 1U);
    EXPECT_EQ(TJsonValue_size(root), 2U);

    TJsonValue_t *cloned_modes = TJsonValue_member(clone, "modes");
    ASSERT_NE(cloned_modes, nullptr);
    EXPECT_EQ(TJsonValue_size(cloned_modes), 2U);
    EXPECT_STREQ(TJsonValue_asString(TJsonValue_item(cloned_modes, 0)), "linear");

    EXPECT_EQ(TJsonValue_delete(&clone), RET_SUCCESS);
    EXPECT_EQ(TJsonValue_delete(&root), RET_SUCCESS);
}

TEST(JsonReaderTest, ParseBuildsExpectedValueTree) {
    const std::string json = R"({"sensor":"imx335","enabled":true,"gain":12.5,"channels":[0,1,2]})";

    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    TJsonValue_t *root = nullptr;
    ASSERT_EQ(TJsonReader_parse(reader, json.data(), json.data() + json.size(), &root), RET_SUCCESS);
    ASSERT_NE(root, nullptr);

    TJsonValue_t *sensor = TJsonValue_member(root, "sensor");
    TJsonValue_t *enabled = TJsonValue_member(root, "enabled");
    TJsonValue_t *gain = TJsonValue_member(root, "gain");
    TJsonValue_t *channels = TJsonValue_member(root, "channels");

    ASSERT_NE(sensor, nullptr);
    ASSERT_NE(enabled, nullptr);
    ASSERT_NE(gain, nullptr);
    ASSERT_NE(channels, nullptr);

    EXPECT_STREQ(TJsonValue_asString(sensor), "imx335");
    EXPECT_TRUE(TJsonValue_asBoolean(enabled));
    EXPECT_NEAR(TJsonValue_asFloat(gain), 12.5, 1e-9);
    EXPECT_EQ(TJsonValue_size(channels), 3U);
    EXPECT_EQ(TJsonValue_itemAsInteger(channels, 2), 2);

    EXPECT_EQ(TJsonValue_delete(&root), RET_SUCCESS);
    EXPECT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderTest, LoadAndInvalidInputPathsBehaveAsExpected) {
    const fs::path path = fs::temp_directory_path() / "userapps_unit_test_json_reader.json";
    {
        std::ofstream out(path);
        ASSERT_TRUE(out.is_open());
        out << R"({"mode":"linear","exposure":33})";
    }

    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    TJsonValue_t *root = nullptr;
    ASSERT_EQ(TJsonReader_load(reader, path.c_str(), &root), RET_SUCCESS);
    ASSERT_NE(root, nullptr);
    EXPECT_STREQ(TJsonValue_asString(TJsonValue_member(root, "mode")), "linear");
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(root, "exposure")), 33);
    EXPECT_EQ(TJsonValue_delete(&root), RET_SUCCESS);

    const std::string invalid_json = R"({"sensor":true,,})";
    EXPECT_EQ(TJsonReader_parse(reader,
                                invalid_json.data(),
                                invalid_json.data() + invalid_json.size(),
                                &root),
              RET_FAILURE);
    EXPECT_EQ(root, nullptr);

    EXPECT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
    std::error_code ec;
    fs::remove(path, ec);
}
