#include <gtest/gtest.h>

#include <climits>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

extern "C" {
#include "common_error.h"
#include "json_value.h"
}

namespace {

void deleteValue(TJsonValue_t** value) {
    if (value && *value) {
        TJsonValue_delete(value);
    }
}

}  // namespace

// ============================================================================
// Parameterized Tests for JSON Value Creation
// ============================================================================

class JsonValueTypeParamTest 
    : public ::testing::TestWithParam<TJsonValueType_t> {
};

TEST_P(JsonValueTypeParamTest, CreateAndDelete) {
    TJsonValue_t* value = nullptr;
    int result = TJsonValue_create(GetParam(), &value);
    
    if (GetParam() == TJsonValueType_Null ||
        GetParam() == TJsonValueType_Array ||
        GetParam() == TJsonValueType_Object) {
        ASSERT_EQ(result, RET_SUCCESS);
        ASSERT_NE(value, nullptr);
        EXPECT_EQ(value->type, GetParam());
    }
    
    deleteValue(&value);
}

TEST_P(JsonValueTypeParamTest, ClonePreservesType) {
    TJsonValue_t* original = nullptr;
    TJsonValue_create(GetParam(), &original);
    
    if (original) {
        TJsonValue_t* clone = nullptr;
        int result = TJsonValue_clone(original, &clone);
        
        if (result == RET_SUCCESS) {
            ASSERT_NE(clone, nullptr);
            EXPECT_EQ(clone->type, original->type);
        }
        
        deleteValue(&clone);
        deleteValue(&original);
    }
}

INSTANTIATE_TEST_SUITE_P(
    AllJsonTypes,
    JsonValueTypeParamTest,
    ::testing::Values(
        TJsonValueType_Null,
        TJsonValueType_Array,
        TJsonValueType_Boolean,
        TJsonValueType_Float,
        TJsonValueType_Integer,
        TJsonValueType_Object,
        TJsonValueType_String
    )
);

// ============================================================================
// Parameterized Tests for JSON Value Type Conversion
// ============================================================================

class JsonValueConversionTest 
    : public ::testing::TestWithParam<std::tuple<TJsonValueType_t, TJsonValueType_t>> {
};

TEST_P(JsonValueConversionTest, ToConversion) {
    TJsonValueType_t from_type = std::get<0>(GetParam());
    TJsonValueType_t to_type = std::get<1>(GetParam());
    
    TJsonValue_t* value = nullptr;
    TJsonValue_create(from_type, &value);
    
    if (value) {
        // Initialize with a value if needed
        if (from_type == TJsonValueType_Integer) {
            TJsonValue_assignAsInteger(value, 42);
        } else if (from_type == TJsonValueType_Float) {
            TJsonValue_assignAsFloat(value, 3.14);
        } else if (from_type == TJsonValueType_String) {
            TJsonValue_assignAsString(value, "test");
        } else if (from_type == TJsonValueType_Boolean) {
            TJsonValue_assignAsBoolean(value, true);
        }
        
        int result = TJsonValue_to(value, to_type);
        
        // Some conversions should succeed, others may fail
        // We just verify no crash and type is set correctly on success
        if (result == RET_SUCCESS) {
            EXPECT_EQ(value->type, to_type);
        }
        
        deleteValue(&value);
    }
}

// Test common conversions
INSTANTIATE_TEST_SUITE_P(
    CommonConversions,
    JsonValueConversionTest,
    ::testing::Values(
        std::make_tuple(TJsonValueType_Integer, TJsonValueType_String),
        std::make_tuple(TJsonValueType_Float, TJsonValueType_String),
        std::make_tuple(TJsonValueType_Boolean, TJsonValueType_String),
        std::make_tuple(TJsonValueType_String, TJsonValueType_Integer),
        std::make_tuple(TJsonValueType_Integer, TJsonValueType_Float),
        std::make_tuple(TJsonValueType_Float, TJsonValueType_Integer)
    )
);

// ============================================================================
// Parameterized Tests for Integer Values
// ============================================================================

class JsonIntegerValueTest 
    : public ::testing::TestWithParam<long> {
};

TEST_P(JsonIntegerValueTest, CreateAndRetrieve) {
    long test_value = GetParam();
    
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createInteger(test_value, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Integer);
    EXPECT_EQ(TJsonValue_asInteger(value), test_value);
    
    deleteValue(&value);
}

TEST_P(JsonIntegerValueTest, AddToObjectAndRetrieve) {
    long test_value = GetParam();
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    ASSERT_EQ(TJsonValue_addIntegerToObject(obj, "key", test_value), RET_SUCCESS);
    
    TJsonValue_t* member = TJsonValue_member(obj, "key");
    ASSERT_NE(member, nullptr);
    EXPECT_EQ(TJsonValue_asInteger(member), test_value);
    
    deleteValue(&obj);
}

TEST_P(JsonIntegerValueTest, AddToArrayAndRetrieve) {
    long test_value = GetParam();
    
    TJsonValue_t* arr = nullptr;
    TJsonValue_createNull(&arr);
    
    ASSERT_EQ(TJsonValue_addIntegerToArray(arr, test_value), RET_SUCCESS);
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 0), test_value);
    
    deleteValue(&arr);
}

INSTANTIATE_TEST_SUITE_P(
    IntegerRange,
    JsonIntegerValueTest,
    ::testing::Values(
        0L,
        1L,
        -1L,
        42L,
        -42L,
        LONG_MAX,
        LONG_MIN,
        1000000L
    )
);

// ============================================================================
// Parameterized Tests for Float Values
// ============================================================================

class JsonFloatValueTest 
    : public ::testing::TestWithParam<double> {
};

TEST_P(JsonFloatValueTest, CreateAndRetrieve) {
    double test_value = GetParam();
    
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createFloat(test_value, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Float);
    EXPECT_NEAR(TJsonValue_asFloat(value), test_value, 1e-9);
    
    deleteValue(&value);
}

TEST_P(JsonFloatValueTest, AddToObjectAndRetrieve) {
    double test_value = GetParam();
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    ASSERT_EQ(TJsonValue_addFloatToObject(obj, "key", test_value), RET_SUCCESS);
    
    TJsonValue_t* member = TJsonValue_member(obj, "key");
    ASSERT_NE(member, nullptr);
    EXPECT_NEAR(TJsonValue_asFloat(member), test_value, 1e-9);
    
    deleteValue(&obj);
}

INSTANTIATE_TEST_SUITE_P(
    FloatRange,
    JsonFloatValueTest,
    ::testing::Values(
        0.0,
        1.0,
        -1.0,
        3.14159265359,
        -2.71828182845,
        1e-10,
        1e10,
        std::numeric_limits<double>::epsilon()
    )
);

// ============================================================================
// Parameterized Tests for String Values
// ============================================================================

class JsonStringValueTest 
    : public ::testing::TestWithParam<std::string> {
};

TEST_P(JsonStringValueTest, CreateAndRetrieve) {
    std::string test_value = GetParam();
    
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createString(test_value.c_str(), &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_String);
    EXPECT_STREQ(TJsonValue_asString(value), test_value.c_str());
    
    deleteValue(&value);
}

TEST_P(JsonStringValueTest, AddToObjectAndRetrieve) {
    std::string test_value = GetParam();
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    ASSERT_EQ(TJsonValue_addStringToObject(obj, "key", test_value.c_str()), RET_SUCCESS);
    
    TJsonValue_t* member = TJsonValue_member(obj, "key");
    ASSERT_NE(member, nullptr);
    EXPECT_STREQ(TJsonValue_asString(member), test_value.c_str());
    
    deleteValue(&obj);
}

INSTANTIATE_TEST_SUITE_P(
    StringVariations,
    JsonStringValueTest,
    ::testing::Values(
        std::string(""),
        std::string("hello"),
        std::string("Hello, World!"),
        std::string("Special chars: !@#$%^&*()"),
        std::string("Unicode: \xC3\xA9"),  // é in UTF-8
        std::string("Whitespace: \t\n\r"),
        std::string("Numbers: 12345"),
        std::string("Very long string with lots of content to test memory allocation "
                   "and handling of strings that are longer than typical short strings "
                   "that might be optimized differently in some implementations")
    )
);

// ============================================================================
// Parameterized Tests for Boolean Values
// ============================================================================

class JsonBooleanValueTest 
    : public ::testing::TestWithParam<bool> {
};

TEST_P(JsonBooleanValueTest, CreateAndRetrieve) {
    bool test_value = GetParam();
    
    TJsonValue_t* value = nullptr;
    ASSERT_EQ(TJsonValue_createBoolean(test_value, &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    
    EXPECT_EQ(value->type, TJsonValueType_Boolean);
    EXPECT_EQ(TJsonValue_asBoolean(value), test_value);
    
    deleteValue(&value);
}

TEST_P(JsonBooleanValueTest, AddToObjectAndRetrieve) {
    bool test_value = GetParam();
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    ASSERT_EQ(TJsonValue_addBooleanToObject(obj, "key", test_value), RET_SUCCESS);
    
    TJsonValue_t* member = TJsonValue_member(obj, "key");
    ASSERT_NE(member, nullptr);
    EXPECT_EQ(TJsonValue_asBoolean(member), test_value);
    
    deleteValue(&obj);
}

INSTANTIATE_TEST_SUITE_P(
    BooleanValues,
    JsonBooleanValueTest,
    ::testing::Values(true, false)
);

// ============================================================================
// Parameterized Tests for Array Operations
// ============================================================================

class JsonArraySizeTest 
    : public ::testing::TestWithParam<size_t> {
};

TEST_P(JsonArraySizeTest, AddMultipleElements) {
    size_t count = GetParam();
    
    TJsonValue_t* arr = nullptr;
    TJsonValue_createNull(&arr);
    
    for (size_t i = 0; i < count; i++) {
        ASSERT_EQ(TJsonValue_addIntegerToArray(arr, static_cast<long>(i)), RET_SUCCESS);
    }
    
    EXPECT_EQ(TJsonValue_size(arr), count);
    
    // Verify all elements
    for (size_t i = 0; i < count; i++) {
        EXPECT_EQ(TJsonValue_itemAsInteger(arr, i), static_cast<long>(i));
    }
    
    deleteValue(&arr);
}

INSTANTIATE_TEST_SUITE_P(
    ArraySizes,
    JsonArraySizeTest,
    ::testing::Values(0U, 1U, 5U, 10U, 100U)
);

// ============================================================================
// Parameterized Tests for Object Operations
// ============================================================================

class JsonObjectSizeTest 
    : public ::testing::TestWithParam<size_t> {
};

TEST_P(JsonObjectSizeTest, AddMultipleMembers) {
    size_t count = GetParam();
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        ASSERT_EQ(TJsonValue_addIntegerToObject(obj, key, static_cast<long>(i)), RET_SUCCESS);
    }
    
    EXPECT_EQ(TJsonValue_size(obj), count);
    
    // Verify all members
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        TJsonValue_t* member = TJsonValue_member(obj, key);
        ASSERT_NE(member, nullptr);
        EXPECT_EQ(TJsonValue_asInteger(member), static_cast<long>(i));
    }
    
    deleteValue(&obj);
}

INSTANTIATE_TEST_SUITE_P(
    ObjectSizes,
    JsonObjectSizeTest,
    ::testing::Values(0U, 1U, 5U, 10U, 100U)
);

// ============================================================================
// Parameterized Tests for Error Codes
// ============================================================================

class CommonErrorTextTest 
    : public ::testing::TestWithParam<std::pair<int, const char*>> {
};

TEST_P(CommonErrorTextTest, ErrorTextMatches) {
    int error_code = GetParam().first;
    const char* expected = GetParam().second;
    
    const char* result = TCommonError_text(error_code);
    EXPECT_STREQ(result, expected);
}

INSTANTIATE_TEST_SUITE_P(
    AllErrorCodes,
    CommonErrorTextTest,
    ::testing::Values(
        std::make_pair(RET_SUCCESS, "RET_SUCCESS"),
        std::make_pair(RET_FAILURE, "RET_FAILURE"),
        std::make_pair(RET_NOT_SUPPORT, "RET_NOT_SUPPORT"),
        std::make_pair(RET_BUSY, "RET_BUSY"),
        std::make_pair(RET_CANCELED, "RET_CANCELED"),
        std::make_pair(RET_OUT_OF_MEMORY, "RET_OUT_OF_MEMORY"),
        std::make_pair(RET_OUT_OF_RANGE, "RET_OUT_OF_RANGE"),
        std::make_pair(RET_IDLE, "RET_IDLE"),
        std::make_pair(RET_WRONG_HANDLE, "RET_WRONG_HANDLE"),
        std::make_pair(RET_NULL_POINTER, "RET_NULL_POINTER"),
        std::make_pair(RET_NOT_AVAILABLE, "RET_NOT_AVAILABLE"),
        std::make_pair(RET_DIVISION_BY_ZERO, "RET_DIVISION_BY_ZERO"),
        std::make_pair(RET_WRONG_STATE, "RET_WRONG_STATE"),
        std::make_pair(RET_INVALID_PARM, "RET_INVALID_PARM"),
        std::make_pair(RET_PENDING, "RET_PENDING"),
        std::make_pair(RET_WRONG_CONFIG, "RET_WRONG_CONFIG"),
        std::make_pair(RET_TIME_OUT, "RET_TIME_OUT"),
        std::make_pair(RET_UNSUPPORT_ID, "RET_UNSUPPORT_ID")
    )
);
