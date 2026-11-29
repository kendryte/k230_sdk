#include <gtest/gtest.h>

#include <cstdlib>
#include <vector>

extern "C" {
#include "common_dqueue.h"
#include "common_error.h"
#include "common_semaphore.h"
#include "common_string.h"
}

namespace {

int cleanup_int_pointer(void **pp_data) {
    if (pp_data && *pp_data) {
        std::free(*pp_data);
        *pp_data = nullptr;
    }
    return RET_SUCCESS;
}

int *make_int(int value) {
    int *ptr = static_cast<int *>(std::malloc(sizeof(int)));
    EXPECT_NE(ptr, nullptr);
    if (ptr) {
        *ptr = value;
    }
    return ptr;
}

}  // namespace

TEST(CommonDQueueTest, PushPopMaintainsExpectedOrder) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);

    void *value1 = make_int(1);
    void *value2 = make_int(2);
    void *value3 = make_int(3);

    ASSERT_EQ(TCommonDQueue_pushBack(handle, &value1), RET_SUCCESS);
    ASSERT_EQ(value1, nullptr);
    ASSERT_EQ(TCommonDQueue_pushBack(handle, &value2), RET_SUCCESS);
    ASSERT_EQ(value2, nullptr);
    ASSERT_EQ(TCommonDQueue_pushFront(handle, &value3), RET_SUCCESS);
    ASSERT_EQ(value3, nullptr);

    void *front = nullptr;
    void *back = nullptr;
    ASSERT_EQ(TCommonDQueue_front(handle, &front), RET_SUCCESS);
    ASSERT_EQ(*static_cast<int *>(front), 3);
    ASSERT_EQ(TCommonDQueue_back(handle, &back), RET_SUCCESS);
    ASSERT_EQ(*static_cast<int *>(back), 2);

    void *popped = nullptr;
    ASSERT_EQ(TCommonDQueue_popFront(handle, &popped), RET_SUCCESS);
    ASSERT_EQ(*static_cast<int *>(popped), 3);
    std::free(popped);

    popped = nullptr;
    ASSERT_EQ(TCommonDQueue_popFront(handle, &popped), RET_SUCCESS);
    ASSERT_EQ(*static_cast<int *>(popped), 1);
    std::free(popped);

    popped = nullptr;
    ASSERT_EQ(TCommonDQueue_popBack(handle, &popped), RET_SUCCESS);
    ASSERT_EQ(*static_cast<int *>(popped), 2);
    std::free(popped);

    popped = nullptr;
    EXPECT_EQ(TCommonDQueue_popFront(handle, &popped), RET_OUT_OF_RANGE);
    EXPECT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
    EXPECT_EQ(handle, 0U);
}

TEST(CommonDQueueTest, CleanupUsesDeleteHandlerAndLeavesQueueEmpty) {
    TCommonDQueueOpenParam_t open_param = {};
    open_param.pDeleteDataHandler = cleanup_int_pointer;

    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(&open_param, &handle), RET_SUCCESS);

    for (int value : {4, 5, 6}) {
        void *ptr = make_int(value);
        ASSERT_EQ(TCommonDQueue_pushBack(handle, &ptr), RET_SUCCESS);
        ASSERT_EQ(ptr, nullptr);
    }

    ASSERT_EQ(TCommonDQueue_cleanup(handle), RET_SUCCESS);

    void *front = nullptr;
    EXPECT_EQ(TCommonDQueue_front(handle, &front), RET_OUT_OF_RANGE);
    EXPECT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonSemaphoreTest, TimeoutAndPostBehaviorWorkOnHost) {
    TCommonSemaphoreOpenParam_t open_param = {};
    open_param.value = 0;

    TCommonSemaphoreHandle_t handle = 0;
    ASSERT_EQ(TCommonSemaphore_open(&open_param, &handle), RET_SUCCESS);

    EXPECT_EQ(TCommonSemaphore_waitTimeout(handle, 10), RET_TIME_OUT);
    ASSERT_EQ(TCommonSemaphore_post(handle), RET_SUCCESS);
    EXPECT_EQ(TCommonSemaphore_waitTimeout(handle, 10), RET_SUCCESS);

    EXPECT_EQ(TCommonSemaphore_close(&handle), RET_SUCCESS);
    EXPECT_EQ(handle, 0U);
}

TEST(CommonStringTest, DuplicateAndCaseInsensitiveComparisonBehaveAsExpected) {
    char *copy = TCommonString_duplicatedWithLength("AlphaBeta", 5);
    ASSERT_NE(copy, nullptr);
    EXPECT_STREQ(copy, "Alpha");
    std::free(copy);

    EXPECT_TRUE(TCommonString_equal("MixedCase", "mixedcase", true));
    EXPECT_FALSE(TCommonString_equal("MixedCase", "mixedcase", false));
    EXPECT_TRUE(TCommonString_equalWithLength("PrefixOnly", "prefixZZZ", 6, true));
}
