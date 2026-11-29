#include <gtest/gtest.h>

#include <climits>
#include <cstring>
#include <string>

extern "C" {
#include "common_base64.h"
#include "common_convert.h"
#include "common_error.h"
}

namespace {

// Helper to free base64 encoded/decoded strings
void free_base64_result(char* ptr) {
    if (ptr) {
        std::free(ptr);
    }
}

}  // namespace

// ============================================================================
// TCommonBase64_encode Tests
// ============================================================================

TEST(CommonBase64Test, EncodeEmptyString_ReturnsEmptyString) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("", 0, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 0U);
    EXPECT_STREQ(encoded, "");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_SingleCharacter) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("A", 1, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 4U);  // Always padded to multiple of 4
    EXPECT_STREQ(encoded, "QQ==");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_TwoCharacters) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("AB", 2, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 4U);
    EXPECT_STREQ(encoded, "QUI=");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_ThreeCharacters_NoPadding) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("ABC", 3, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 4U);
    EXPECT_STREQ(encoded, "QUJD");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_MultipleOfThree_NoPadding) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("ABCDEF", 6, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 8U);
    EXPECT_STREQ(encoded, "QUJDREVG");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_HelloWorld) {
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode("Hello, World!", 13, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 20U);  // 4 * ceil(13/3) = 20
    EXPECT_STREQ(encoded, "SGVsbG8sIFdvcmxkIQ==");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_BinaryData) {
    const char binary_data[] = "\x00\x01\x02\x03\xFF\xFE\xFD";
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode(binary_data, 7, &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 12U);  // 4 * ceil(7/3) = 12
    EXPECT_STREQ(encoded, "AAECA//+/Q==");
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_SpecialCharacters) {
    const char* special = "!@#$%^&*()_+-=[]{}|;':\",./<>?";
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode(special, strlen(special), &output_length);
    
    ASSERT_NE(encoded, nullptr);
    // Verify it produces valid base64 (only A-Za-z0-9+/=)
    for (size_t i = 0; i < output_length; i++) {
        char c = encoded[i];
        EXPECT_TRUE((c >= 'A' && c <= 'Z') || 
                    (c >= 'a' && c <= 'z') || 
                    (c >= '0' && c <= '9') || 
                    c == '+' || c == '/' || c == '=');
    }
    
    free_base64_result(encoded);
}

TEST(CommonBase64Test, Encode_LargeData) {
    std::string large_data(1000, 'x');
    size_t output_length = 0;
    char* encoded = TCommonBase64_encode(large_data.c_str(), large_data.size(), &output_length);
    
    ASSERT_NE(encoded, nullptr);
    EXPECT_EQ(output_length, 1336U);  // 4 * ceil(1000/3) = 1336
    
    free_base64_result(encoded);
}

// ============================================================================
// TCommonBase64_decode Tests
// ============================================================================

TEST(CommonBase64Test, Decode_EmptyString) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("", 0, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 0U);
    EXPECT_STREQ(decoded, "");
    
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Decode_SingleCharacterWithPadding) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("QQ==", 4, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 1U);
    EXPECT_STREQ(decoded, "A");
    
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Decode_TwoCharactersWithPadding) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("QUI=", 4, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 2U);
    EXPECT_STREQ(decoded, "AB");
    
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Decode_ThreeCharactersNoPadding) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("QUJD", 4, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 3U);
    EXPECT_STREQ(decoded, "ABC");
    
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Decode_HelloWorld) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("SGVsbG8sIFdvcmxkIQ==", 20, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 13U);
    EXPECT_STREQ(decoded, "Hello, World!");
    
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Decode_InvalidLength_NotMultipleOf4) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("QQQ", 3, &output_length);
    
    EXPECT_EQ(decoded, nullptr);  // Should fail for invalid length
}

TEST(CommonBase64Test, Decode_InvalidCharacters) {
    size_t output_length = 0;
    // Contains invalid character '!'
    char* decoded = TCommonBase64_decode("QQ!!", 4, &output_length);
    
    // Behavior depends on implementation - may return null or garbage
    // We just verify it doesn't crash
    if (decoded) {
        free_base64_result(decoded);
    }
}

TEST(CommonBase64Test, Decode_BinaryData) {
    size_t output_length = 0;
    char* decoded = TCommonBase64_decode("AAECA//+/Q==", 12, &output_length);
    
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(output_length, 7U);
    EXPECT_EQ(decoded[0], '\x00');
    EXPECT_EQ(decoded[1], '\x01');
    EXPECT_EQ(decoded[2], '\x02');
    EXPECT_EQ(decoded[3], '\x03');
    EXPECT_EQ(static_cast<unsigned char>(decoded[4]), 0xFF);
    EXPECT_EQ(static_cast<unsigned char>(decoded[5]), 0xFE);
    EXPECT_EQ(static_cast<unsigned char>(decoded[6]), 0xFD);
    
    free_base64_result(decoded);
}

// ============================================================================
// Roundtrip Tests
// ============================================================================

TEST(CommonBase64Test, Roundtrip_EmptyString) {
    const char* original = "";
    size_t enc_len = 0;
    char* encoded = TCommonBase64_encode(original, strlen(original), &enc_len);
    ASSERT_NE(encoded, nullptr);
    
    size_t dec_len = 0;
    char* decoded = TCommonBase64_decode(encoded, enc_len, &dec_len);
    ASSERT_NE(decoded, nullptr);
    
    EXPECT_EQ(strlen(original), dec_len);
    EXPECT_STREQ(original, decoded);
    
    free_base64_result(encoded);
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Roundtrip_ShortString) {
    const char* original = "Hello";
    size_t enc_len = 0;
    char* encoded = TCommonBase64_encode(original, strlen(original), &enc_len);
    ASSERT_NE(encoded, nullptr);
    
    size_t dec_len = 0;
    char* decoded = TCommonBase64_decode(encoded, enc_len, &dec_len);
    ASSERT_NE(decoded, nullptr);
    
    EXPECT_EQ(strlen(original), dec_len);
    EXPECT_STREQ(original, decoded);
    
    free_base64_result(encoded);
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Roundtrip_LongString) {
    std::string original = "The quick brown fox jumps over the lazy dog. "
                          "Pack my box with five dozen liquor jugs. "
                          "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    size_t enc_len = 0;
    char* encoded = TCommonBase64_encode(original.c_str(), original.size(), &enc_len);
    ASSERT_NE(encoded, nullptr);
    
    size_t dec_len = 0;
    char* decoded = TCommonBase64_decode(encoded, enc_len, &dec_len);
    ASSERT_NE(decoded, nullptr);
    
    EXPECT_EQ(original.size(), dec_len);
    EXPECT_EQ(std::string(decoded, dec_len), original);
    
    free_base64_result(encoded);
    free_base64_result(decoded);
}

TEST(CommonBase64Test, Roundtrip_BinaryData) {
    char original[256];
    for (int i = 0; i < 256; i++) {
        original[i] = static_cast<char>(i);
    }
    
    size_t enc_len = 0;
    char* encoded = TCommonBase64_encode(original, 256, &enc_len);
    ASSERT_NE(encoded, nullptr);
    
    size_t dec_len = 0;
    char* decoded = TCommonBase64_decode(encoded, enc_len, &dec_len);
    ASSERT_NE(decoded, nullptr);
    
    EXPECT_EQ(dec_len, 256U);
    for (int i = 0; i < 256; i++) {
        EXPECT_EQ(static_cast<unsigned char>(decoded[i]), static_cast<unsigned char>(i));
    }
    
    free_base64_result(encoded);
    free_base64_result(decoded);
}

// ============================================================================
// TCommonConvert Tests
// ============================================================================

TEST(CommonConvertTest, Float2Double_PreservesValue) {
    float f = 3.14159f;
    double d = TCommonConvert_float2double(f);
    
    // The function truncates to 6 decimal places
    EXPECT_NEAR(d, 3.141590, 1e-6);
}

TEST(CommonConvertTest, Float2Double_NegativeValue) {
    float f = -2.71828f;
    double d = TCommonConvert_float2double(f);
    
    EXPECT_NEAR(d, -2.718280, 1e-6);
}

TEST(CommonConvertTest, Float2Double_Zero) {
    float f = 0.0f;
    double d = TCommonConvert_float2double(f);
    
    EXPECT_EQ(d, 0.0);
}

TEST(CommonConvertTest, Float2Double_LargeValue) {
    float f = 123456.789f;
    double d = TCommonConvert_float2double(f);
    
    EXPECT_NEAR(d, 123456.789062, 1e-5);  // Float precision limit
}

TEST(CommonConvertTest, Float2Double_SmallValue) {
    float f = 0.000001f;
    double d = TCommonConvert_float2double(f);
    
    EXPECT_NEAR(d, 0.000001, 1e-7);
}

TEST(CommonConvertTest, Hex2long_Lowercase) {
    long result = TCommonConvert_hex2long("deadbeef");
    EXPECT_EQ(result, 0xDEADBEEFL);
}

TEST(CommonConvertTest, Hex2long_Uppercase) {
    long result = TCommonConvert_hex2long("DEADBEEF");
    EXPECT_EQ(result, 0xDEADBEEFL);
}

TEST(CommonConvertTest, Hex2long_MixedCase) {
    long result = TCommonConvert_hex2long("DeAdBeEf");
    EXPECT_EQ(result, 0xDEADBEEFL);
}

TEST(CommonConvertTest, Hex2long_WithPrefix) {
    long result = TCommonConvert_hex2long("0x1234");
    EXPECT_EQ(result, 0x1234L);
}

TEST(CommonConvertTest, Hex2long_Zero) {
    long result = TCommonConvert_hex2long("0");
    EXPECT_EQ(result, 0L);
}

TEST(CommonConvertTest, Hex2long_SingleDigit) {
    long result = TCommonConvert_hex2long("f");
    EXPECT_EQ(result, 15L);
}

TEST(CommonConvertTest, Hex2long_MaxLong) {
    long result = TCommonConvert_hex2long("7fffffffffffffff");
    EXPECT_EQ(result, LONG_MAX);
}

TEST(CommonConvertTest, Hex2long_InvalidInput_ReturnsZero) {
    long result = TCommonConvert_hex2long("xyz");  // x,y,z are not hex
    EXPECT_EQ(result, 0L);  // strtol returns 0 for invalid input
}

TEST(CommonConvertTest, Hex2long_EmptyString) {
    long result = TCommonConvert_hex2long("");
    EXPECT_EQ(result, 0L);
}

TEST(CommonConvertTest, ULong2Hex_BasicValue) {
    char buffer[32] = {0};
    char* result = TCommonConvert_uLong2Hex(255UL, buffer);
    
    EXPECT_EQ(result, buffer);
    EXPECT_STREQ(result, "0xff");
}

TEST(CommonConvertTest, ULong2Hex_Zero) {
    char buffer[32] = {0};
    char* result = TCommonConvert_uLong2Hex(0UL, buffer);
    
    EXPECT_STREQ(result, "0x0");
}

TEST(CommonConvertTest, ULong2Hex_LargeValue) {
    char buffer[32] = {0};
    char* result = TCommonConvert_uLong2Hex(0x123456789ABCDEFUL, buffer);
    
    EXPECT_STREQ(result, "0x123456789abcdef");
}

TEST(CommonConvertTest, ULong2Hex_NullBuffer_Allocates) {
    char* result = TCommonConvert_uLong2Hex(42UL, nullptr);
    
    ASSERT_NE(result, nullptr);
    EXPECT_STREQ(result, "0x2a");
    std::free(result);
}

TEST(CommonConvertTest, ULong2Hex_MaxULong) {
    char buffer[32] = {0};
    char* result = TCommonConvert_uLong2Hex(ULONG_MAX, buffer);
    
    // ULONG_MAX is typically 0xFFFFFFFFFFFFFFFF on 64-bit
    EXPECT_STREQ(result, "0xffffffffffffffff");
}

// ============================================================================
// TCommonError_text Tests
// ============================================================================

TEST(CommonErrorTest, Text_RET_SUCCESS) {
    EXPECT_STREQ(TCommonError_text(RET_SUCCESS), "RET_SUCCESS");
}

TEST(CommonErrorTest, Text_RET_FAILURE) {
    EXPECT_STREQ(TCommonError_text(RET_FAILURE), "RET_FAILURE");
}

TEST(CommonErrorTest, Text_RET_NOT_SUPPORT) {
    EXPECT_STREQ(TCommonError_text(RET_NOT_SUPPORT), "RET_NOT_SUPPORT");
}

TEST(CommonErrorTest, Text_RET_BUSY) {
    EXPECT_STREQ(TCommonError_text(RET_BUSY), "RET_BUSY");
}

TEST(CommonErrorTest, Text_RET_CANCELED) {
    EXPECT_STREQ(TCommonError_text(RET_CANCELED), "RET_CANCELED");
}

TEST(CommonErrorTest, Text_RET_OUT_OF_MEMORY) {
    EXPECT_STREQ(TCommonError_text(RET_OUT_OF_MEMORY), "RET_OUT_OF_MEMORY");
}

TEST(CommonErrorTest, Text_RET_OUT_OF_RANGE) {
    EXPECT_STREQ(TCommonError_text(RET_OUT_OF_RANGE), "RET_OUT_OF_RANGE");
}

TEST(CommonErrorTest, Text_RET_IDLE) {
    EXPECT_STREQ(TCommonError_text(RET_IDLE), "RET_IDLE");
}

TEST(CommonErrorTest, Text_RET_WRONG_HANDLE) {
    EXPECT_STREQ(TCommonError_text(RET_WRONG_HANDLE), "RET_WRONG_HANDLE");
}

TEST(CommonErrorTest, Text_RET_NULL_POINTER) {
    EXPECT_STREQ(TCommonError_text(RET_NULL_POINTER), "RET_NULL_POINTER");
}

TEST(CommonErrorTest, Text_RET_NOT_AVAILABLE) {
    EXPECT_STREQ(TCommonError_text(RET_NOT_AVAILABLE), "RET_NOT_AVAILABLE");
}

TEST(CommonErrorTest, Text_RET_DIVISION_BY_ZERO) {
    EXPECT_STREQ(TCommonError_text(RET_DIVISION_BY_ZERO), "RET_DIVISION_BY_ZERO");
}

TEST(CommonErrorTest, Text_RET_WRONG_STATE) {
    EXPECT_STREQ(TCommonError_text(RET_WRONG_STATE), "RET_WRONG_STATE");
}

TEST(CommonErrorTest, Text_RET_INVALID_PARM) {
    EXPECT_STREQ(TCommonError_text(RET_INVALID_PARM), "RET_INVALID_PARM");
}

TEST(CommonErrorTest, Text_RET_PENDING) {
    EXPECT_STREQ(TCommonError_text(RET_PENDING), "RET_PENDING");
}

TEST(CommonErrorTest, Text_RET_WRONG_CONFIG) {
    EXPECT_STREQ(TCommonError_text(RET_WRONG_CONFIG), "RET_WRONG_CONFIG");
}

TEST(CommonErrorTest, Text_RET_TIME_OUT) {
    EXPECT_STREQ(TCommonError_text(RET_TIME_OUT), "RET_TIME_OUT");
}

TEST(CommonErrorTest, Text_RET_UNSUPPORT_ID) {
    EXPECT_STREQ(TCommonError_text(RET_UNSUPPORT_ID), "RET_UNSUPPORT_ID");
}

TEST(CommonErrorTest, Text_UnknownError) {
    EXPECT_STREQ(TCommonError_text(-9999), "UNKNOWN ERROR");
}

TEST(CommonErrorTest, Text_ZeroIsSuccess) {
    // Assuming RET_SUCCESS is 0
    EXPECT_STREQ(TCommonError_text(0), "RET_SUCCESS");
}
