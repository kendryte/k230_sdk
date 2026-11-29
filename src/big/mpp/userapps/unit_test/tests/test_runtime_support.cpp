#include <gtest/gtest.h>

extern "C" {
#include "common_tracer.h"
}

// Global test environment for setting up test-wide fixtures
class UnitTestEnvironment : public ::testing::Environment {
public:
    void SetUp() override {
        TCommonTracerOpenParam_t tracer_open_param = {};
        tracer_open_param.pTracer = stderr;
        tracer_open_param.isColor = false;

        ASSERT_EQ(TCommonTracer_open(&tracer_open_param, &TCommonTracerHandle),
                  RET_SUCCESS);
    }

    void TearDown() override {
        if (TCommonTracerHandle) {
            EXPECT_EQ(TCommonTracer_close(&TCommonTracerHandle), RET_SUCCESS);
        }
    }
};

// Register the environment
static UnitTestEnvironment* const g_env = 
    static_cast<UnitTestEnvironment*>(::testing::AddGlobalTestEnvironment(new UnitTestEnvironment));

// Basic sanity test to ensure the test framework is working
TEST(RuntimeSupportTest, TestFrameworkIsOperational) {
    // This test verifies that gtest is properly linked and functional
    EXPECT_TRUE(true);
}

TEST(RuntimeSupportTest, BasicAssertionsWork) {
    int value = 42;
    EXPECT_EQ(value, 42);
    EXPECT_NE(value, 0);
    EXPECT_GT(value, 0);
    EXPECT_LT(value, 100);
    
    const char* str = "hello";
    EXPECT_STREQ(str, "hello");
    EXPECT_STRNE(str, "world");
}
