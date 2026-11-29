#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

extern "C" {
#include "common_error.h"
#include "json_value.h"
#include "json_writer.h"
}

namespace fs = std::filesystem;

namespace {

TJsonValue_t* createNull() {
    TJsonValue_t* value = nullptr;
    TJsonValue_createNull(&value);
    return value;
}

void deleteValue(TJsonValue_t** value) {
    if (value && *value) {
        TJsonValue_delete(value);
    }
}

std::string read_file_content(const char* path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return "";
    }
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

}  // namespace

// ============================================================================
// TJsonWriter_open Tests
// ============================================================================

TEST(JsonWriterOpenTest, Open_DefaultParameters) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    ASSERT_NE(writer, 0U);
    
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
    EXPECT_EQ(writer, 0U);
}

TEST(JsonWriterOpenTest, Open_CustomIndent) {
    TJsonWriterOpenParam_t open_param = {};
    std::snprintf(open_param.indent, sizeof(open_param.indent), "%s", "\t");
    open_param.elementNumberPerLine = 1;
    open_param.decimals = 6;
    
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addFloatToObject(obj, "value", 3.14159265);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    // Should contain tab indentation
    EXPECT_NE(std::string(text).find("\t"), std::string::npos);
    // Should have 6 decimal places
    EXPECT_NE(std::string(text).find("3.141593"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterOpenTest, Open_NullParameters) {
    TJsonWriterHandle_t writer = 0;
    
    // Passing null should use defaults
    ASSERT_EQ(TJsonWriter_open(nullptr, &writer), RET_SUCCESS);
    ASSERT_NE(writer, 0U);
    
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

// ============================================================================
// TJsonWriter_stringify Tests
// ============================================================================

TEST(JsonWriterStringifyTest, Stringify_EmptyObject) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    TJsonValue_t* obj = createNull();
    ASSERT_EQ(TJsonValue_to(obj, TJsonValueType_Object), RET_SUCCESS);
    char* text = nullptr;

    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    ASSERT_NE(text, nullptr);

    EXPECT_STREQ(text, "{}");

    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStringifyTest, Stringify_EmptyArray) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    TJsonValue_t* arr = createNull();
    ASSERT_EQ(TJsonValue_to(arr, TJsonValueType_Array), RET_SUCCESS);
    char* text = nullptr;

    ASSERT_EQ(TJsonWriter_stringify(writer, arr, &text), RET_SUCCESS);

    EXPECT_STREQ(text, "[]");

    std::free(text);
    deleteValue(&arr);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStringifyTest, Stringify_SimpleObject) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "name", "test");
    TJsonValue_addIntegerToObject(obj, "value", 42);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("\"name\""), std::string::npos);
    EXPECT_NE(output.find("\"test\""), std::string::npos);
    EXPECT_NE(output.find("\"value\""), std::string::npos);
    EXPECT_NE(output.find("42"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStringifyTest, Stringify_NestedObject) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.indent[0] = ' ';
    open_param.indent[1] = ' ';
    open_param.indent[2] = '\0';
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* root = createNull();
    TJsonValue_t* inner = createNull();
    TJsonValue_addStringToObject(inner, "key", "value");
    TJsonValue_addValueToObject(root, "inner", inner);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, root, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("\"inner\""), std::string::npos);
    EXPECT_NE(output.find("\"key\""), std::string::npos);
    
    std::free(text);
    deleteValue(&root);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStringifyTest, Stringify_ArrayWithMultipleElements) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* arr = createNull();
    TJsonValue_addIntegerToArray(arr, 1);
    TJsonValue_addIntegerToArray(arr, 2);
    TJsonValue_addIntegerToArray(arr, 3);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, arr, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("[1,2,3]"), std::string::npos);
    
    std::free(text);
    deleteValue(&arr);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStringifyTest, Stringify_MixedTypes) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "str", "hello");
    TJsonValue_addIntegerToObject(obj, "int", 42);
    TJsonValue_addFloatToObject(obj, "float", 3.14);
    TJsonValue_addBooleanToObject(obj, "bool", true);
    // Add null value using createNull + addValueToObject
    TJsonValue_t* null_val = nullptr;
    TJsonValue_createNull(&null_val);
    TJsonValue_addValueToObject(obj, "null", null_val);

    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);

    std::string output(text);
    EXPECT_NE(output.find("\"str\""), std::string::npos);
    EXPECT_NE(output.find("\"int\""), std::string::npos);
    EXPECT_NE(output.find("\"float\""), std::string::npos);
    EXPECT_NE(output.find("\"bool\""), std::string::npos);
    EXPECT_NE(output.find("\"null\""), std::string::npos);

    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

// ============================================================================
// TJsonWriter_save Tests
// ============================================================================

TEST(JsonWriterSaveTest, Save_ToFile) {
    const fs::path path = fs::temp_directory_path() / "unit_test_json_writer.json";
    
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "sensor", "imx335");
    TJsonValue_addIntegerToObject(obj, "gain", 100);
    
    ASSERT_EQ(TJsonWriter_save(writer, obj, path.c_str()), RET_SUCCESS);
    
    // Verify file exists and contains expected content
    std::string content = read_file_content(path.c_str());
    EXPECT_NE(content.find("\"sensor\""), std::string::npos);
    EXPECT_NE(content.find("\"imx335\""), std::string::npos);
    EXPECT_NE(content.find("\"gain\""), std::string::npos);
    
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
    
    std::error_code ec;
    fs::remove(path, ec);
}

TEST(JsonWriterSaveTest, Save_NestedStructure) {
    const fs::path path = fs::temp_directory_path() / "unit_test_json_nested.json";
    
    TJsonWriterOpenParam_t open_param = {};
    open_param.indent[0] = ' ';
    open_param.indent[1] = ' ';
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    // Create: { "config": { "items": [1, 2, 3] } }
    TJsonValue_t* root = createNull();
    TJsonValue_t* config = createNull();
    TJsonValue_t* items = createNull();
    TJsonValue_addIntegerToArray(items, 1);
    TJsonValue_addIntegerToArray(items, 2);
    TJsonValue_addIntegerToArray(items, 3);
    TJsonValue_addValueToObject(config, "items", items);
    TJsonValue_addValueToObject(root, "config", config);
    
    ASSERT_EQ(TJsonWriter_save(writer, root, path.c_str()), RET_SUCCESS);
    
    std::string content = read_file_content(path.c_str());
    EXPECT_NE(content.find("\"config\""), std::string::npos);
    EXPECT_NE(content.find("\"items\""), std::string::npos);
    
    deleteValue(&root);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
    
    std::error_code ec;
    fs::remove(path, ec);
}

TEST(JsonWriterSaveTest, Save_ToInvalidPath_ReturnsError) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "key", "value");
    
    // Try to save to invalid path
    int result = TJsonWriter_save(writer, obj, "/nonexistent/directory/path.json");
    EXPECT_EQ(result, RET_FAILURE);
    
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterSaveTest, Save_OverwriteExistingFile) {
    const fs::path path = fs::temp_directory_path() / "unit_test_json_overwrite.json";
    
    // Create initial file
    {
        std::ofstream out(path);
        out << "{\"old\": \"content\"}";
    }
    
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "new", "content");
    
    ASSERT_EQ(TJsonWriter_save(writer, obj, path.c_str()), RET_SUCCESS);
    
    // Verify file was overwritten
    std::string content = read_file_content(path.c_str());
    EXPECT_NE(content.find("\"new\""), std::string::npos);
    EXPECT_EQ(content.find("\"old\""), std::string::npos);
    
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
    
    std::error_code ec;
    fs::remove(path, ec);
}

// ============================================================================
// Indentation Configuration Tests
// ============================================================================

TEST(JsonWriterIndentTest, NoIndent_Minified) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.indent[0] = '\0';  // No indent
    open_param.elementNumberPerLine = 10;  // All on one line
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addIntegerToObject(obj, "a", 1);
    TJsonValue_addIntegerToObject(obj, "b", 2);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    // Should be compact
    std::string output(text);
    EXPECT_EQ(output.find("\n"), std::string::npos);  // No newlines
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterIndentTest, TabIndent) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.indent[0] = '\t';
    open_param.indent[1] = '\0';
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_t* inner = createNull();
    TJsonValue_addStringToObject(inner, "key", "value");
    TJsonValue_addValueToObject(obj, "inner", inner);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("\t"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterIndentTest, FourSpaceIndent) {
    TJsonWriterOpenParam_t open_param = {};
    std::snprintf(open_param.indent, sizeof(open_param.indent), "%s", "    ");
    open_param.elementNumberPerLine = 1;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_t* inner = createNull();
    TJsonValue_addStringToObject(inner, "key", "value");
    TJsonValue_addValueToObject(obj, "inner", inner);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("    "), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

// ============================================================================
// Decimal Precision Tests
// ============================================================================

TEST(JsonWriterDecimalTest, Decimals_Zero) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.decimals = 0;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addFloatToObject(obj, "value", 3.14159);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    // Should round to integer
    std::string output(text);
    EXPECT_NE(output.find("3"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterDecimalTest, Decimals_Two) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.decimals = 2;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addFloatToObject(obj, "value", 3.14159);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("3.14"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterDecimalTest, Decimals_Six) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.decimals = 6;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addFloatToObject(obj, "value", 3.14159265);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("3.141593"), std::string::npos);  // Rounded
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterDecimalTest, Decimals_NegativeFloat) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.decimals = 4;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    TJsonValue_addFloatToObject(obj, "value", -2.7182818);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    
    std::string output(text);
    EXPECT_NE(output.find("-2.7183"), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

// ============================================================================
// ElementNumberPerLine Tests
// ============================================================================

TEST(JsonWriterElementPerLineTest, OneElementPerLine) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 1;
    open_param.indent[0] = ' ';
    open_param.indent[1] = ' ';
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* arr = createNull();
    TJsonValue_addIntegerToArray(arr, 1);
    TJsonValue_addIntegerToArray(arr, 2);
    TJsonValue_addIntegerToArray(arr, 3);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, arr, &text), RET_SUCCESS);
    
    std::string output(text);
    // Each element on its own line
    int newline_count = std::count(output.begin(), output.end(), '\n');
    EXPECT_GE(newline_count, 2);
    
    std::free(text);
    deleteValue(&arr);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterElementPerLineTest, MultipleElementsPerLine) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 10;  // More than array size
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* arr = createNull();
    for (int i = 0; i < 5; i++) {
        TJsonValue_addIntegerToArray(arr, i);
    }
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, arr, &text), RET_SUCCESS);
    
    std::string output(text);
    // Should be more compact
    int newline_count = std::count(output.begin(), output.end(), '\n');
    EXPECT_LE(newline_count, 2);
    
    std::free(text);
    deleteValue(&arr);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

// ============================================================================
// Stress Tests
// ============================================================================

TEST(JsonWriterStressTest, LargeArray) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 10;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* arr = createNull();
    for (int i = 0; i < 1000; i++) {
        TJsonValue_addIntegerToArray(arr, i);
    }
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, arr, &text), RET_SUCCESS);
    ASSERT_NE(text, nullptr);
    
    std::string output(text);
    EXPECT_GT(output.size(), 1000U);
    EXPECT_NE(output.find("[0,1,2"), std::string::npos);
    
    std::free(text);
    deleteValue(&arr);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStressTest, DeepNesting) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    // Create deeply nested structure: { "a": { "b": { "c": ... { "value": 42 } } } }
    TJsonValue_t* root = createNull();
    TJsonValue_t* current = root;
    for (int i = 0; i < 50; i++) {
        TJsonValue_t* inner = createNull();
        TJsonValue_addValueToObject(current, "level", inner);
        current = TJsonValue_member(current, "level");
        ASSERT_NE(current, nullptr);
    }
    TJsonValue_addIntegerToObject(current, "value", 42);
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, root, &text), RET_SUCCESS);
    ASSERT_NE(text, nullptr);
    
    std::string output(text);
    EXPECT_NE(output.find("42"), std::string::npos);
    
    std::free(text);
    deleteValue(&root);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStressTest, ManyObjectMembers) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 5;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = createNull();
    for (int i = 0; i < 100; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%d", i);
        TJsonValue_addIntegerToObject(obj, key, i);
    }
    
    char* text = nullptr;
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    ASSERT_NE(text, nullptr);
    
    std::string output(text);
    EXPECT_GT(output.size(), 500U);
    EXPECT_NE(output.find("\"key_0\""), std::string::npos);
    EXPECT_NE(output.find("\"key_99\""), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    EXPECT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}
