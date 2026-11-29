#include <gtest/gtest.h>

#include <climits>
#include <cmath>
#include <cstring>
#include <string>

extern "C" {
#include "common_error.h"
#include "json_value.h"
}

namespace {

// Helper to create JSON values of different types
TJsonValue_t* createNull() {
    TJsonValue_t* value = nullptr;
    TJsonValue_createNull(&value);
    return value;
}

TJsonValue_t* createBoolean(bool val) {
    TJsonValue_t* value = nullptr;
    TJsonValue_createBoolean(val, &value);
    return value;
}

TJsonValue_t* createFloat(double val) {
    TJsonValue_t* value = nullptr;
    TJsonValue_createFloat(val, &value);
    return value;
}

TJsonValue_t* createInteger(long val) {
    TJsonValue_t* value = nullptr;
    TJsonValue_createInteger(val, &value);
    return value;
}

TJsonValue_t* createString(const char* val) {
    TJsonValue_t* value = nullptr;
    TJsonValue_createString(val, &value);
    return value;
}

void deleteValue(TJsonValue_t** value) {
    if (value && *value) {
        TJsonValue_delete(value);
    }
}

}  // namespace

// ============================================================================
// TJsonValue_create* Tests
// ============================================================================

TEST(JsonValueCreateTest, CreateNull) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createNull(&value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Null);
    EXPECT_TRUE(TJsonValue_isEmpty(value));
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateBoolean_True) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createBoolean(true, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Boolean);
    EXPECT_TRUE(TJsonValue_asBoolean(value));
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateBoolean_False) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createBoolean(false, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Boolean);
    EXPECT_FALSE(TJsonValue_asBoolean(value));
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateFloat_Positive) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createFloat(3.14159, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Float);
    EXPECT_NEAR(TJsonValue_asFloat(value), 3.14159, 1e-9);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateFloat_Negative) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createFloat(-2.71828, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Float);
    EXPECT_NEAR(TJsonValue_asFloat(value), -2.71828, 1e-9);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateFloat_Zero) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createFloat(0.0, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Float);
    EXPECT_EQ(TJsonValue_asFloat(value), 0.0);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateInteger_Positive) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createInteger(42, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), 42);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateInteger_Negative) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createInteger(-100, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), -100);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateInteger_Zero) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createInteger(0, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), 0);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateInteger_LargeValue) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createInteger(LONG_MAX, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), LONG_MAX);
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateString_Empty) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createString("", &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "");
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateString_Normal) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createString("Hello, World!", &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "Hello, World!");
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateString_WithNulls) {
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createString("Hello\0World", &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "Hello");
    
    deleteValue(&value);
}

TEST(JsonValueCreateTest, CreateString_NullPointer) {
    TJsonValue_t* value = nullptr;
    // Passing NULL should be handled gracefully
    int result = TJsonValue_createString(nullptr, &value);
    
    // Either fails or creates empty string
    if (result == RET_SUCCESS) {
        EXPECT_NE(value, nullptr);
        deleteValue(&value);
    } else {
        EXPECT_EQ(result, RET_FAILURE);
    }
}

// ============================================================================
// TJsonValue_clean Tests
// ============================================================================

TEST(JsonValueCleanTest, Clean_NullValue) {
    // Cleaning null should be safe
    EXPECT_EQ(TJsonValue_clean(nullptr), RET_SUCCESS);
}

TEST(JsonValueCleanTest, Clean_EmptyObject) {
    TJsonValue_t* obj = createNull();
    ASSERT_EQ(TJsonValue_addStringToObject(obj, "key", "value"), RET_SUCCESS);
    
    EXPECT_EQ(TJsonValue_clean(obj), RET_SUCCESS);
    EXPECT_TRUE(TJsonValue_isEmpty(obj));
    
    deleteValue(&obj);
}

TEST(JsonValueCleanTest, Clean_EmptyArray) {
    TJsonValue_t* arr = createNull();
    ASSERT_EQ(TJsonValue_addStringToArray(arr, "item1"), RET_SUCCESS);
    ASSERT_EQ(TJsonValue_addStringToArray(arr, "item2"), RET_SUCCESS);
    
    EXPECT_EQ(TJsonValue_clean(arr), RET_SUCCESS);
    EXPECT_TRUE(TJsonValue_isEmpty(arr));
    
    deleteValue(&arr);
}

// ============================================================================
// TJsonValue_swap Tests
// ============================================================================

TEST(JsonValueSwapTest, Swap_TwoIntegers) {
    TJsonValue_t* a = createInteger(10);
    TJsonValue_t* b = createInteger(20);
    
    ASSERT_EQ(TJsonValue_swap(a, b), RET_SUCCESS);
    
    EXPECT_EQ(TJsonValue_asInteger(a), 20);
    EXPECT_EQ(TJsonValue_asInteger(b), 10);
    
    deleteValue(&a);
    deleteValue(&b);
}

TEST(JsonValueSwapTest, Swap_IntegerAndString) {
    TJsonValue_t* a = createInteger(42);
    TJsonValue_t* b = createString("hello");
    
    ASSERT_EQ(TJsonValue_swap(a, b), RET_SUCCESS);
    
    EXPECT_STREQ(TJsonValue_asString(a), "hello");
    EXPECT_EQ(TJsonValue_asInteger(b), 42);
    
    deleteValue(&a);
    deleteValue(&b);
}

TEST(JsonValueSwapTest, Swap_ObjectAndArray) {
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "key", "value");
    
    TJsonValue_t* arr = createNull();
    TJsonValue_addStringToArray(arr, "item");
    
    ASSERT_EQ(TJsonValue_swap(obj, arr), RET_SUCCESS);
    
    EXPECT_EQ(TJsonValue_size(obj), 1U);
    EXPECT_STREQ(TJsonValue_asString(TJsonValue_item(obj, 0)), "item");
    
    EXPECT_EQ(TJsonValue_size(arr), 1U);
    EXPECT_STREQ(TJsonValue_asString(TJsonValue_member(arr, "key")), "value");
    
    deleteValue(&obj);
    deleteValue(&arr);
}

TEST(JsonValueSwapTest, Swap_NullValues) {
    TJsonValue_t* a = createNull();
    TJsonValue_t* b = createNull();
    
    EXPECT_EQ(TJsonValue_swap(a, b), RET_SUCCESS);
    
    deleteValue(&a);
    deleteValue(&b);
}

// ============================================================================
// TJsonValue_to Tests (Type Conversion)
// ============================================================================

TEST(JsonValueToTest, To_IntegerToString) {
    TJsonValue_t* value = createInteger(123);
    
    EXPECT_EQ(TJsonValue_to(value, TJsonValueType_String), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "123");
    
    deleteValue(&value);
}

TEST(JsonValueToTest, To_FloatToString) {
    TJsonValue_t* value = createFloat(3.14);
    
    EXPECT_EQ(TJsonValue_to(value, TJsonValueType_String), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_String);
    // Note: exact format depends on implementation
    EXPECT_NE(TJsonValue_asString(value), nullptr);
    
    deleteValue(&value);
}

TEST(JsonValueToTest, To_BooleanToString) {
    TJsonValue_t* value = createBoolean(true);
    
    EXPECT_EQ(TJsonValue_to(value, TJsonValueType_String), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "true");
    
    deleteValue(&value);
}

TEST(JsonValueToTest, To_StringToInteger) {
    TJsonValue_t* value = createString("456");
    
    EXPECT_EQ(TJsonValue_to(value, TJsonValueType_Integer), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), 456);
    
    deleteValue(&value);
}

TEST(JsonValueToTest, To_SameType) {
    TJsonValue_t* value = createInteger(789);
    
    EXPECT_EQ(TJsonValue_to(value, TJsonValueType_Integer), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), 789);
    
    deleteValue(&value);
}

// ============================================================================
// TJsonValue_assign Tests
// ============================================================================

TEST(JsonValueAssignTest, Assign_IntegerToInteger) {
    TJsonValue_t* target = createInteger(0);
    TJsonValue_t* source = createInteger(42);
    
    EXPECT_EQ(TJsonValue_assign(target, source), RET_SUCCESS);
    EXPECT_EQ(TJsonValue_asInteger(target), 42);
    
    // Source should be unchanged
    EXPECT_EQ(TJsonValue_asInteger(source), 42);
    
    deleteValue(&target);
    deleteValue(&source);
}

TEST(JsonValueAssignTest, Assign_StringToString) {
    TJsonValue_t* target = createString("old");
    TJsonValue_t* source = createString("new");
    
    EXPECT_EQ(TJsonValue_assign(target, source), RET_SUCCESS);
    EXPECT_STREQ(TJsonValue_asString(target), "new");
    
    deleteValue(&target);
    deleteValue(&source);
}

TEST(JsonValueAssignTest, Assign_ObjectDeepCopy) {
    TJsonValue_t* target = createNull();
    TJsonValue_t* source = createNull();
    TJsonValue_addStringToObject(source, "key", "value");
    
    EXPECT_EQ(TJsonValue_assign(target, source), RET_SUCCESS);
    
    // Verify deep copy - modifying source shouldn't affect target
    TJsonValue_addStringToObject(source, "key2", "value2");
    EXPECT_EQ(TJsonValue_size(target), 1U);
    EXPECT_EQ(TJsonValue_size(source), 2U);
    
    deleteValue(&target);
    deleteValue(&source);
}

// ============================================================================
// TJsonValue_assignAs* Tests
// ============================================================================

TEST(JsonValueAssignAsTest, AssignAsBoolean) {
    TJsonValue_t* value = createNull();
    
    EXPECT_EQ(TJsonValue_assignAsBoolean(value, true), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_Boolean);
    EXPECT_TRUE(TJsonValue_asBoolean(value));
    
    EXPECT_EQ(TJsonValue_assignAsBoolean(value, false), RET_SUCCESS);
    EXPECT_FALSE(TJsonValue_asBoolean(value));
    
    deleteValue(&value);
}

TEST(JsonValueAssignAsTest, AssignAsFloat) {
    TJsonValue_t* value = createNull();
    
    EXPECT_EQ(TJsonValue_assignAsFloat(value, 2.718), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_Float);
    EXPECT_NEAR(TJsonValue_asFloat(value), 2.718, 1e-9);
    
    deleteValue(&value);
}

TEST(JsonValueAssignAsTest, AssignAsInteger) {
    TJsonValue_t* value = createNull();
    
    EXPECT_EQ(TJsonValue_assignAsInteger(value, 100), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), 100);
    
    deleteValue(&value);
}

TEST(JsonValueAssignAsTest, AssignAsString) {
    TJsonValue_t* value = createNull();
    
    EXPECT_EQ(TJsonValue_assignAsString(value, "test"), RET_SUCCESS);
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), "test");
    
    deleteValue(&value);
}

// ============================================================================
// TJsonValue_itemAs* Tests
// ============================================================================

TEST(JsonValueItemAsTest, ItemAsBoolean) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addBooleanToArray(arr, true);
    TJsonValue_addBooleanToArray(arr, false);
    
    EXPECT_TRUE(TJsonValue_itemAsBoolean(arr, 0));
    EXPECT_FALSE(TJsonValue_itemAsBoolean(arr, 1));
    
    deleteValue(&arr);
}

TEST(JsonValueItemAsTest, ItemAsFloat) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addFloatToArray(arr, 1.1);
    TJsonValue_addFloatToArray(arr, 2.2);
    
    EXPECT_NEAR(TJsonValue_itemAsFloat(arr, 0), 1.1, 1e-9);
    EXPECT_NEAR(TJsonValue_itemAsFloat(arr, 1), 2.2, 1e-9);
    
    deleteValue(&arr);
}

TEST(JsonValueItemAsTest, ItemAsInteger) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addIntegerToArray(arr, 10);
    TJsonValue_addIntegerToArray(arr, 20);
    
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 0), 10);
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 1), 20);
    
    deleteValue(&arr);
}

TEST(JsonValueItemAsTest, ItemAsString) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addStringToArray(arr, "first");
    TJsonValue_addStringToArray(arr, "second");
    
    EXPECT_STREQ(TJsonValue_itemAsString(arr, 0), "first");
    EXPECT_STREQ(TJsonValue_itemAsString(arr, 1), "second");
    
    deleteValue(&arr);
}

// ============================================================================
// TJsonValue_clone Deep Copy Tests
// ============================================================================

TEST(JsonValueCloneTest, Clone_Null) {
    TJsonValue_t* original = createNull();
    TJsonValue_t* clone = nullptr;
    
    EXPECT_EQ(TJsonValue_clone(original, &clone), RET_SUCCESS);
    ASSERT_NE(clone, nullptr);
    EXPECT_EQ(clone->type, TJsonValueType_Null);
    
    // Modify original - clone should be unaffected
    TJsonValue_addStringToObject(original, "key", "value");
    EXPECT_TRUE(TJsonValue_isEmpty(clone));
    
    deleteValue(&original);
    deleteValue(&clone);
}

TEST(JsonValueCloneTest, Clone_DeepNestedObject) {
    // Create: { "level1": { "level2": { "level3": "deep" } } }
    TJsonValue_t* root = createNull();
    TJsonValue_t* level1 = createNull();
    TJsonValue_t* level2 = createNull();
    TJsonValue_addStringToObject(level2, "level3", "deep");
    TJsonValue_addValueToObject(level1, "level2", level2);
    TJsonValue_addValueToObject(root, "level1", level1);
    
    TJsonValue_t* clone = nullptr;
    EXPECT_EQ(TJsonValue_clone(root, &clone), RET_SUCCESS);
    ASSERT_NE(clone, nullptr);
    
    // Verify structure
    TJsonValue_t* c_level1 = TJsonValue_member(clone, "level1");
    TJsonValue_t* c_level2 = TJsonValue_member(c_level1, "level2");
    TJsonValue_t* c_level3 = TJsonValue_member(c_level2, "level3");
    EXPECT_STREQ(TJsonValue_asString(c_level3), "deep");
    
    // Modify original - clone should be unaffected
    TJsonValue_addStringToObject(c_level3, "sibling", "value");
    TJsonValue_t* o_level3 = TJsonValue_member(
        TJsonValue_member(TJsonValue_member(root, "level1"), "level2"), "level3");
    EXPECT_EQ(TJsonValue_size(o_level3), 0U);  // Original unchanged
    
    deleteValue(&root);
    deleteValue(&clone);
}

TEST(JsonValueCloneTest, Clone_ArrayWithMixedTypes) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addIntegerToArray(arr, 42);
    TJsonValue_addStringToArray(arr, "text");
    TJsonValue_addBooleanToArray(arr, true);
    TJsonValue_addFloatToArray(arr, 3.14);
    
    TJsonValue_t* clone = nullptr;
    EXPECT_EQ(TJsonValue_clone(arr, &clone), RET_SUCCESS);
    
    EXPECT_EQ(TJsonValue_itemAsInteger(clone, 0), 42);
    EXPECT_STREQ(TJsonValue_itemAsString(clone, 1), "text");
    EXPECT_TRUE(TJsonValue_itemAsBoolean(clone, 2));
    EXPECT_NEAR(TJsonValue_itemAsFloat(clone, 3), 3.14, 1e-9);
    
    deleteValue(&arr);
    deleteValue(&clone);
}

// ============================================================================
// TJsonValue_isEmpty Tests
// ============================================================================

TEST(JsonValueIsEmptyTest, IsEmpty_NullType) {
    TJsonValue_t* value = createNull();
    EXPECT_TRUE(TJsonValue_isEmpty(value));
    deleteValue(&value);
}

TEST(JsonValueIsEmptyTest, IsEmpty_EmptyObject) {
    TJsonValue_t* obj = createNull();
    EXPECT_TRUE(TJsonValue_isEmpty(obj));
    deleteValue(&obj);
}

TEST(JsonValueIsEmptyTest, IsEmpty_EmptyArray) {
    TJsonValue_t* arr = createNull();
    EXPECT_TRUE(TJsonValue_isEmpty(arr));
    deleteValue(&arr);
}

TEST(JsonValueIsEmptyTest, IsEmpty_ObjectWithMembers) {
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "key", "value");
    EXPECT_FALSE(TJsonValue_isEmpty(obj));
    deleteValue(&obj);
}

TEST(JsonValueIsEmptyTest, IsEmpty_ArrayWithElements) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addStringToArray(arr, "item");
    EXPECT_FALSE(TJsonValue_isEmpty(arr));
    deleteValue(&arr);
}

TEST(JsonValueIsEmptyTest, IsEmpty_NonContainerTypes) {
    TJsonValue_t* str = createString("hello");
    EXPECT_FALSE(TJsonValue_isEmpty(str));  // String with content is not empty
    deleteValue(&str);
    
    TJsonValue_t* empty_str = createString("");
    EXPECT_TRUE(TJsonValue_isEmpty(empty_str));  // Empty string is empty
    deleteValue(&empty_str);
}

// ============================================================================
// TJsonValue_size Tests
// ============================================================================

TEST(JsonValueSizeTest, Size_Object) {
    TJsonValue_t* obj = createNull();
    EXPECT_EQ(TJsonValue_size(obj), 0U);
    
    TJsonValue_addStringToObject(obj, "a", "1");
    EXPECT_EQ(TJsonValue_size(obj), 1U);
    
    TJsonValue_addStringToObject(obj, "b", "2");
    EXPECT_EQ(TJsonValue_size(obj), 2U);
    
    deleteValue(&obj);
}

TEST(JsonValueSizeTest, Size_Array) {
    TJsonValue_t* arr = createNull();
    EXPECT_EQ(TJsonValue_size(arr), 0U);
    
    TJsonValue_addStringToArray(arr, "1");
    EXPECT_EQ(TJsonValue_size(arr), 1U);
    
    TJsonValue_addStringToArray(arr, "2");
    EXPECT_EQ(TJsonValue_size(arr), 2U);
    
    deleteValue(&arr);
}

TEST(JsonValueSizeTest, Size_Primitives) {
    TJsonValue_t* num = createInteger(42);
    EXPECT_EQ(TJsonValue_size(num), 0U);  // Primitives have size 0
    deleteValue(&num);
    
    TJsonValue_t* str = createString("hello");
    EXPECT_EQ(TJsonValue_size(str), 0U);
    deleteValue(&str);
}

// ============================================================================
// Edge Cases and Error Handling
// ============================================================================

TEST(JsonValueEdgeTest, Member_NonExistentKey) {
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "existing", "value");
    
    TJsonValue_t* missing = TJsonValue_member(obj, "missing");
    ASSERT_NE(missing, nullptr);
    EXPECT_EQ(missing->type, TJsonValueType_Null);
    
    deleteValue(&obj);
}

TEST(JsonValueEdgeTest, Item_OutOfBounds) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addStringToArray(arr, "item");
    
    TJsonValue_t* out_of_bounds = TJsonValue_item(arr, 100);
    ASSERT_NE(out_of_bounds, nullptr);
    EXPECT_EQ(out_of_bounds->type, TJsonValueType_Null);
    
    deleteValue(&arr);
}

TEST(JsonValueEdgeTest, RemoveMember_NonExistent) {
    TJsonValue_t* obj = createNull();
    TJsonValue_addStringToObject(obj, "existing", "value");
    
    int result = TJsonValue_removeMemberFromObject(obj, "nonexistent");
    EXPECT_EQ(result, RET_FAILURE);
    
    deleteValue(&obj);
}

TEST(JsonValueEdgeTest, RemoveElement_OutOfBounds) {
    TJsonValue_t* arr = createNull();
    TJsonValue_addStringToArray(arr, "item");
    
    int result = TJsonValue_removeElementFromArray(arr, 100);
    EXPECT_EQ(result, RET_FAILURE);
    
    deleteValue(&arr);
}

TEST(JsonValueEdgeTest, AddValueToObject_NullKey) {
    TJsonValue_t* obj = createNull();
    TJsonValue_t* value = createString("test");
    
    int result = TJsonValue_addValueToObject(obj, nullptr, value);
    // Should handle null key gracefully
    EXPECT_TRUE(result == RET_FAILURE || result == RET_SUCCESS);
    
    if (result == RET_SUCCESS) {
        // Value should be consumed
        deleteValue(&obj);
    } else {
        deleteValue(&value);
        deleteValue(&obj);
    }
}
