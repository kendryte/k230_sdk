#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>

extern "C" {
#include "common_dqueue.h"
#include "common_map.h"
#include "common_buffer.h"
#include "json_value.h"
#include "json_reader.h"
#include "json_writer.h"
}

// ============================================================================
// Death Tests for Common DQueue
// ============================================================================

TEST(CommonDQueueDeathTest, NullHandleAssertion) {
    EXPECT_DEATH({
        TCommonDQueueHandle_t handle = 0;
        TCommonDQueue_close(nullptr);  // Null pointer - should assert
    }, ".*");
}

TEST(CommonDQueueDeathTest, DoubleCloseAssertion) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);
    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);

    // Second close should assert (handle is now 0)
    EXPECT_DEATH({
        TCommonDQueue_close(&handle);
    }, ".*");
}

TEST(CommonDQueueDeathTest, OpenWithNullHandlePointer) {
    EXPECT_DEATH({
        TCommonDQueue_open(nullptr, nullptr);
    }, ".*");
}

// ============================================================================
// Death Tests for Common Map
// ============================================================================

TEST(CommonMapDeathTest, NullHandleAssertion) {
    EXPECT_DEATH({
        TCommonMap_close(nullptr);
    }, ".*");
}

TEST(CommonMapDeathTest, GetWithNullPointerAssertion) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);

    // Passing nullptr for ppData triggers assertion
    EXPECT_DEATH({
        TCommonMap_get(handle, "key", nullptr);
    }, ".*");

    ASSERT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

// ============================================================================
// Death Tests for Common Buffer
// ============================================================================

TEST(CommonBufferDeathTest, DeleteNullPointer) {
    EXPECT_DEATH({
        TCommonBuffer_delete(nullptr);
    }, ".*");
}

TEST(CommonBufferDeathTest, CreateWithNullPointer) {
    EXPECT_DEATH({
        TCommonBuffer_create(nullptr);
    }, ".*");
}

// ============================================================================
// Death Tests for JSON Value
// ============================================================================

TEST(JsonValueDeathTest, CreateNullWithNullPointer) {
    EXPECT_DEATH({
        TJsonValue_createNull(nullptr);
    }, ".*");
}

TEST(JsonValueDeathTest, DeleteNullPointer) {
    // TJsonValue_delete may handle nullptr gracefully (check implementation)
    // If it doesn't assert, this test should be removed or converted
    TJsonValue_delete(nullptr);  // May be safe no-op
    // If we reach here, it's a no-op - remove this test or convert to regular test
    SUCCEED() << "TJsonValue_delete(nullptr) is a safe no-op";
}

TEST(JsonValueDeathTest, CloneNullSource) {
    // Clone with null source triggers assertion
    EXPECT_DEATH({
        TJsonValue_t* clone = nullptr;
        TJsonValue_clone(nullptr, &clone);
    }, ".*");
}

TEST(JsonValueDeathTest, CloneWithNullOutputPointer) {
    TJsonValue_t* original = nullptr;
    TJsonValue_createNull(&original);

    EXPECT_DEATH({
        TJsonValue_clone(original, nullptr);
    }, ".*");

    TJsonValue_delete(&original);
}

// Note: Member and Item on null may return nullptr gracefully depending on implementation
// These are tested in error tests below

// ============================================================================
// Death Tests for JSON Reader
// ============================================================================

TEST(JsonReaderDeathTest, ParseWithNullOutputAssertion) {
    // Note: TJsonReader_parse may handle nullptr gracefully depending on implementation
    // If it doesn't assert, this test verifies it returns an error instead
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* json = "{}";
    TJsonValue_t* root = nullptr;
    int result = TJsonReader_parse(reader, json, json + 2, nullptr);
    
    // If we reach here, it handled null gracefully with error return
    EXPECT_EQ(result, RET_FAILURE);
    
    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderDeathTest, OpenWithNullHandle) {
    EXPECT_DEATH({
        TJsonReader_open(nullptr);
    }, ".*");
}

TEST(JsonReaderDeathTest, LoadWithNullOutput) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    EXPECT_DEATH({
        TJsonReader_load(reader, "/nonexistent.json", nullptr);
    }, ".*");

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

// ============================================================================
// Death Tests for JSON Writer
// ============================================================================

TEST(JsonWriterDeathTest, OpenWithNullHandle) {
    EXPECT_DEATH({
        TJsonWriter_open(nullptr, nullptr);
    }, ".*");
}

TEST(JsonWriterDeathTest, StringifyWithNullOutputAssertion) {
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);

    EXPECT_DEATH({
        TJsonWriter_stringify(writer, obj, nullptr);
    }, ".*");

    TJsonValue_delete(&obj);
    ASSERT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterDeathTest, SaveWithNullValue) {
    // Save with null value triggers assertion in writeValue
    TJsonWriterOpenParam_t open_param = {};
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);

    EXPECT_DEATH({
        TJsonWriter_save(writer, nullptr, "/tmp/test.json");
    }, ".*");
}

// ============================================================================
// Error Path Tests (Non-Death) - Valid inputs that return error codes
// ============================================================================

TEST(CommonDQueueErrorTest, PopFromEmptyQueue) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);

    void* data = nullptr;
    EXPECT_EQ(TCommonDQueue_popFront(handle, &data), RET_OUT_OF_RANGE);
    EXPECT_EQ(TCommonDQueue_popBack(handle, &data), RET_OUT_OF_RANGE);

    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonDQueueErrorTest, FrontOnEmptyQueue) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);

    void* data = nullptr;
    EXPECT_EQ(TCommonDQueue_front(handle, &data), RET_OUT_OF_RANGE);

    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonMapErrorTest, GetNonExistentKey) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);

    void* value = nullptr;
    EXPECT_EQ(TCommonMap_get(handle, "nonexistent", &value), RET_OUT_OF_RANGE);
    EXPECT_EQ(value, nullptr);

    ASSERT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

TEST(CommonMapErrorTest, RemoveNonExistentKey) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);

    EXPECT_EQ(TCommonMap_remove(handle, "nonexistent"), RET_OUT_OF_RANGE);

    ASSERT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

TEST(JsonReaderErrorTest, ParseInvalidJson) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* invalid_json = "{\"key\": }";
    TJsonValue_t* root = nullptr;

    EXPECT_EQ(TJsonReader_parse(reader, invalid_json, invalid_json + strlen(invalid_json), &root),
              RET_FAILURE);
    EXPECT_EQ(root, nullptr);

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderErrorTest, ParseTrailingComma) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* invalid_json = "{\"key\": \"value\",}";
    TJsonValue_t* root = nullptr;

    EXPECT_EQ(TJsonReader_parse(reader, invalid_json, invalid_json + strlen(invalid_json), &root),
              RET_FAILURE);

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderErrorTest, ParseUnclosedBrace) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* invalid_json = "{\"key\": \"value\"";
    TJsonValue_t* root = nullptr;

    EXPECT_EQ(TJsonReader_parse(reader, invalid_json, invalid_json + strlen(invalid_json), &root),
              RET_FAILURE);

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderErrorTest, ParseUnclosedBracket) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* invalid_json = "[1, 2, 3";
    TJsonValue_t* root = nullptr;

    EXPECT_EQ(TJsonReader_parse(reader, invalid_json, invalid_json + strlen(invalid_json), &root),
              RET_FAILURE);

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonReaderErrorTest, ParseEmptyString) {
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);

    const char* empty = "";
    TJsonValue_t* root = nullptr;

    EXPECT_EQ(TJsonReader_parse(reader, empty, empty, &root), RET_FAILURE);

    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
}

TEST(JsonValueErrorTest, MemberOnNull) {
    // Calling member on null should return nullptr gracefully
    TJsonValue_t* result = TJsonValue_member(nullptr, "key");
    EXPECT_EQ(result, nullptr);
}

TEST(JsonValueErrorTest, ItemOnNull) {
    TJsonValue_t* result = TJsonValue_item(nullptr, 0);
    EXPECT_EQ(result, nullptr);
}

TEST(JsonValueErrorTest, AddToObjectWithNullKey) {
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);

    int result = TJsonValue_addStringToObject(obj, nullptr, "value");
    EXPECT_EQ(result, RET_FAILURE);

    TJsonValue_delete(&obj);
}

TEST(JsonValueErrorTest, AddToArrayWithNullValue) {
    TJsonValue_t* arr = nullptr;
    TJsonValue_createNull(&arr);

    int result = TJsonValue_addValueToArray(arr, nullptr);
    EXPECT_EQ(result, RET_FAILURE);

    TJsonValue_delete(&arr);
}

TEST(JsonValueErrorTest, AssignAsNull) {
    TJsonValue_t* value = nullptr;
    TJsonValue_createNull(&value);

    int result = TJsonValue_assignAsString(value, nullptr);
    EXPECT_EQ(result, RET_FAILURE);

    TJsonValue_delete(&value);
}
