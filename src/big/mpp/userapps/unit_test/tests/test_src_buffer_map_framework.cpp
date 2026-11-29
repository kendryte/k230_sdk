#include <gtest/gtest.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

extern "C" {
#include "common_buffer.h"
#include "common_buffer_queue.h"
#include "common_error.h"
#include "common_map.h"
#include "common_memory_stream.h"
}

namespace fs = std::filesystem;

namespace {

TCommonBuffer_t *make_buffer_from_text(const char *text) {
    TCommonBuffer_t *buffer = nullptr;
    EXPECT_EQ(TCommonBuffer_create(&buffer), RET_SUCCESS);
    EXPECT_NE(buffer, nullptr);
    if (!buffer) {
        return nullptr;
    }

    const size_t size = std::strlen(text);
    buffer->pBegin = std::calloc(1, size + 1);
    EXPECT_NE(buffer->pBegin, nullptr);
    if (!buffer->pBegin) {
        TCommonBuffer_delete(&buffer);
        return nullptr;
    }

    std::memcpy(buffer->pBegin, text, size + 1);
    buffer->size = size;
    buffer->isAllocated = true;
    return buffer;
}

}  // namespace

TEST(CommonBufferTest, DuplicateSaveAndLoadRoundTripContent) {
    TCommonBuffer_t *buffer = make_buffer_from_text("buffer-payload");
    ASSERT_NE(buffer, nullptr);

    TCommonBuffer_t *duplicate = nullptr;
    ASSERT_EQ(TCommonBuffer_duplicate(buffer, &duplicate), RET_SUCCESS);
    ASSERT_NE(duplicate, nullptr);
    EXPECT_EQ(duplicate->size, buffer->size);
    EXPECT_STREQ(static_cast<const char *>(duplicate->pBegin),
                 static_cast<const char *>(buffer->pBegin));

    const fs::path path = fs::temp_directory_path() / "userapps_unit_test_buffer.bin";
    ASSERT_EQ(TCommonBuffer_save(buffer, path.c_str()), RET_SUCCESS);

    TCommonBuffer_t loaded = {};
    ASSERT_EQ(TCommonBuffer_load(path.c_str(), &loaded), RET_SUCCESS);
    EXPECT_EQ(loaded.size, buffer->size);
    EXPECT_EQ(std::memcmp(loaded.pBegin, buffer->pBegin, buffer->size), 0);

    EXPECT_EQ(TCommonBuffer_clear(&loaded), RET_SUCCESS);
    EXPECT_EQ(TCommonBuffer_delete(&duplicate), RET_SUCCESS);
    EXPECT_EQ(TCommonBuffer_delete(&buffer), RET_SUCCESS);

    std::error_code ec;
    fs::remove(path, ec);
}

TEST(CommonBufferQueueTest, PushAndPopAcrossChannelsPreserveBuffers) {
    TCommonBufferQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonBufferQueue_open(nullptr, &handle), RET_SUCCESS);

    TCommonBuffer_t *input = make_buffer_from_text("input");
    TCommonBuffer_t *output = make_buffer_from_text("output");
    ASSERT_NE(input, nullptr);
    ASSERT_NE(output, nullptr);

    ASSERT_EQ(TCommonBufferQueue_inputPush(handle, &input), RET_SUCCESS);
    ASSERT_EQ(input, nullptr);
    ASSERT_EQ(TCommonBufferQueue_outputPush(handle, &output), RET_SUCCESS);
    ASSERT_EQ(output, nullptr);

    TCommonBuffer_t *popped_input = nullptr;
    TCommonBuffer_t *popped_output = nullptr;
    ASSERT_EQ(TCommonBufferQueue_inputPop(handle, &popped_input, 10), RET_SUCCESS);
    ASSERT_EQ(TCommonBufferQueue_outputPop(handle, &popped_output, 10), RET_SUCCESS);

    ASSERT_NE(popped_input, nullptr);
    ASSERT_NE(popped_output, nullptr);
    EXPECT_STREQ(static_cast<const char *>(popped_input->pBegin), "input");
    EXPECT_STREQ(static_cast<const char *>(popped_output->pBegin), "output");
    EXPECT_EQ(TCommonBufferQueue_inputPop(handle, &input, 5), RET_TIME_OUT);

    EXPECT_EQ(TCommonBuffer_delete(&popped_input), RET_SUCCESS);
    EXPECT_EQ(TCommonBuffer_delete(&popped_output), RET_SUCCESS);
    EXPECT_EQ(TCommonBufferQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonMapTest, AddGetAndRemoveUpdateLookupState) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);

    int *width = static_cast<int *>(std::malloc(sizeof(int)));
    int *height = static_cast<int *>(std::malloc(sizeof(int)));
    ASSERT_NE(width, nullptr);
    ASSERT_NE(height, nullptr);
    *width = 1920;
    *height = 1080;

    ASSERT_EQ(TCommonMap_add(handle, "width", width), RET_SUCCESS);
    ASSERT_EQ(TCommonMap_add(handle, "height", height), RET_SUCCESS);

    void *value = nullptr;
    ASSERT_EQ(TCommonMap_get(handle, "width", &value), RET_SUCCESS);
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*static_cast<int *>(value), 1920);

    ASSERT_EQ(TCommonMap_remove(handle, "width"), RET_SUCCESS);
    value = nullptr;
    EXPECT_EQ(TCommonMap_get(handle, "width", &value), RET_OUT_OF_RANGE);
    ASSERT_EQ(TCommonMap_get(handle, "height", &value), RET_SUCCESS);
    EXPECT_EQ(*static_cast<int *>(value), 1080);

    EXPECT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

TEST(CommonMemoryStreamTest, OpenAndCloseCaptureWrittenBytes) {
    TCommonMemoryStreamOpenParam_t open_param = {};
    TCommonMemoryStreamHandle_t handle = 0;

    ASSERT_EQ(TCommonMemoryStream_open(&open_param, &handle), RET_SUCCESS);
    ASSERT_NE(open_param.pStream, nullptr);

    std::fputs("abc123", open_param.pStream);
    std::fflush(open_param.pStream);

    ASSERT_EQ(TCommonMemoryStream_close(&handle), RET_SUCCESS);
    ASSERT_NE(open_param.pBuffer, nullptr);
    EXPECT_EQ(open_param.bufferSize, 6U);
    EXPECT_STREQ(open_param.pBuffer, "abc123");

    std::free(open_param.pBuffer);
}
