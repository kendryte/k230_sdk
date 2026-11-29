#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <thread>
#include <vector>

extern "C" {
#include "common_buffer.h"
#include "common_buffer_queue.h"
#include "common_dqueue.h"
#include "common_map.h"
#include "common_semaphore.h"
#include "common_error.h"
#include "json_value.h"
#include "json_reader.h"
#include "json_writer.h"
}

namespace fs = std::filesystem;

namespace {

void deleteValue(TJsonValue_t** value) {
    if (value && *value) {
        TJsonValue_delete(value);
    }
}

void deleteBuffer(TCommonBuffer_t** buffer) {
    if (buffer && *buffer) {
        TCommonBuffer_delete(buffer);
    }
}

}  // namespace

// ============================================================================
// DQueue Stress Tests
// ============================================================================

TEST(CommonDQueueStressTest, PushPop1000Elements) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);
    
    const size_t count = 1000;
    
    // Push 1000 elements
    for (size_t i = 0; i < count; i++) {
        void* ptr = malloc(sizeof(int));
        *static_cast<int*>(ptr) = static_cast<int>(i);
        ASSERT_EQ(TCommonDQueue_pushBack(handle, &ptr), RET_SUCCESS);
    }
    
    // Verify size
    void* front = nullptr;
    ASSERT_EQ(TCommonDQueue_front(handle, &front), RET_SUCCESS);
    EXPECT_EQ(*static_cast<int*>(front), 0);
    
    // Pop and verify all elements in order
    for (size_t i = 0; i < count; i++) {
        void* popped = nullptr;
        ASSERT_EQ(TCommonDQueue_popFront(handle, &popped), RET_SUCCESS);
        EXPECT_EQ(*static_cast<int*>(popped), static_cast<int>(i));
        free(popped);
    }
    
    // Queue should be empty
    void* remaining = nullptr;
    EXPECT_EQ(TCommonDQueue_popFront(handle, &remaining), RET_OUT_OF_RANGE);
    
    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonDQueueStressTest, AlternatingFrontBackOperations) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);
    
    const size_t iterations = 500;
    
    // Alternating push front/back
    for (size_t i = 0; i < iterations; i++) {
        void* front_ptr = malloc(sizeof(int));
        *static_cast<int*>(front_ptr) = static_cast<int>(i);
        ASSERT_EQ(TCommonDQueue_pushFront(handle, &front_ptr), RET_SUCCESS);
        
        void* back_ptr = malloc(sizeof(int));
        *static_cast<int*>(back_ptr) = static_cast<int>(iterations + i);
        ASSERT_EQ(TCommonDQueue_pushBack(handle, &back_ptr), RET_SUCCESS);
    }
    
    // Verify we can pop all elements
    size_t popped_count = 0;
    while (true) {
        void* popped = nullptr;
        int result = TCommonDQueue_popFront(handle, &popped);
        if (result == RET_OUT_OF_RANGE) break;
        
        ASSERT_EQ(result, RET_SUCCESS);
        free(popped);
        popped_count++;
    }
    
    EXPECT_EQ(popped_count, iterations * 2);
    
    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}

TEST(CommonDQueueStressTest, RapidCreateDestroy) {
    const size_t iterations = 100;
    
    for (size_t i = 0; i < iterations; i++) {
        TCommonDQueueHandle_t handle = 0;
        ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);
        
        // Add some elements
        for (int j = 0; j < 10; j++) {
            void* ptr = malloc(sizeof(int));
            *static_cast<int*>(ptr) = j;
            ASSERT_EQ(TCommonDQueue_pushBack(handle, &ptr), RET_SUCCESS);
        }
        
        ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
    }
}

// ============================================================================
// Buffer Stress Tests
// ============================================================================

TEST(CommonBufferStressTest, CreateDelete1000Buffers) {
    const size_t count = 1000;
    std::vector<TCommonBuffer_t*> buffers(count, nullptr);
    
    // Create 1000 buffers
    for (size_t i = 0; i < count; i++) {
        ASSERT_EQ(TCommonBuffer_create(&buffers[i]), RET_SUCCESS);
        ASSERT_NE(buffers[i], nullptr);
    }
    
    // Delete all buffers
    for (size_t i = 0; i < count; i++) {
        TCommonBuffer_delete(&buffers[i]);
        EXPECT_EQ(buffers[i], nullptr);
    }
}

TEST(CommonBufferStressTest, LargeBufferOperations) {
    TCommonBuffer_t* buffer = nullptr;
    ASSERT_EQ(TCommonBuffer_create(&buffer), RET_SUCCESS);
    
    const size_t size = 10 * 1024 * 1024;  // 10 MB
    buffer->pBegin = calloc(1, size);
    ASSERT_NE(buffer->pBegin, nullptr);
    buffer->size = size;
    buffer->isAllocated = true;
    
    // Fill with pattern
    unsigned char* data = static_cast<unsigned char*>(buffer->pBegin);
    for (size_t i = 0; i < size; i++) {
        data[i] = static_cast<unsigned char>(i % 256);
    }
    
    // Save to file
    const fs::path path = fs::temp_directory_path() / "unit_test_large_buffer.bin";
    ASSERT_EQ(TCommonBuffer_save(buffer, path.c_str()), RET_SUCCESS);
    
    // Load back
    TCommonBuffer_t loaded = {};
    ASSERT_EQ(TCommonBuffer_load(path.c_str(), &loaded), RET_SUCCESS);
    
    // Verify content
    EXPECT_EQ(loaded.size, size);
    unsigned char* loaded_data = static_cast<unsigned char*>(loaded.pBegin);
    for (size_t i = 0; i < 1000; i++) {  // Check first 1000 bytes
        EXPECT_EQ(loaded_data[i], static_cast<unsigned char>(i % 256));
    }
    
    TCommonBuffer_clear(&loaded);
    TCommonBuffer_clear(buffer);
    deleteBuffer(&buffer);
    
    std::error_code ec;
    fs::remove(path, ec);
}

TEST(CommonBufferStressTest, DuplicateChain) {
    TCommonBuffer_t* original = nullptr;
    ASSERT_EQ(TCommonBuffer_create(&original), RET_SUCCESS);
    
    const char* content = "Original content for duplication test";
    original->pBegin = strdup(content);
    original->size = strlen(content);
    original->isAllocated = true;
    
    // Create a chain of duplicates
    TCommonBuffer_t* current = original;
    std::vector<TCommonBuffer_t*> chain;
    
    for (int i = 0; i < 100; i++) {
        TCommonBuffer_t* dup = nullptr;
        ASSERT_EQ(TCommonBuffer_duplicate(current, &dup), RET_SUCCESS);
        chain.push_back(dup);
        current = dup;
    }
    
    // Verify last duplicate has same content
    EXPECT_STREQ(static_cast<const char*>(current->pBegin), content);
    
    // Clean up
    for (auto* buf : chain) {
        TCommonBuffer_delete(&buf);
    }
    TCommonBuffer_delete(&original);
}

// ============================================================================
// Buffer Queue Stress Tests
// ============================================================================

TEST(CommonBufferQueueStressTest, PushPop100Buffers) {
    TCommonBufferQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonBufferQueue_open(nullptr, &handle), RET_SUCCESS);
    
    const size_t count = 100;
    
    // Push buffers to input channel
    for (size_t i = 0; i < count; i++) {
        TCommonBuffer_t* buffer = nullptr;
        TCommonBuffer_create(&buffer);
        buffer->pBegin = malloc(100);
        buffer->size = 100;
        buffer->isAllocated = true;
        
        ASSERT_EQ(TCommonBufferQueue_inputPush(handle, &buffer), RET_SUCCESS);
        EXPECT_EQ(buffer, nullptr);  // Ownership transferred
    }
    
    // Pop and verify
    for (size_t i = 0; i < count; i++) {
        TCommonBuffer_t* popped = nullptr;
        ASSERT_EQ(TCommonBufferQueue_inputPop(handle, &popped, 1000), RET_SUCCESS);
        ASSERT_NE(popped, nullptr);
        TCommonBuffer_delete(&popped);
    }
    
    // Should be empty
    TCommonBuffer_t* empty = nullptr;
    EXPECT_EQ(TCommonBufferQueue_inputPop(handle, &empty, 10), RET_TIME_OUT);
    
    ASSERT_EQ(TCommonBufferQueue_close(&handle), RET_SUCCESS);
}

// ============================================================================
// Map Stress Tests
// ============================================================================

TEST(CommonMapStressTest, Insert1000UniqueKeys) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);
    
    const size_t count = 1000;

    // Insert 1000 key-value pairs
    for (size_t i = 0; i < count; i++) {
        int* val = static_cast<int*>(malloc(sizeof(int)));
        *val = static_cast<int>(i);

        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        ASSERT_EQ(TCommonMap_add(handle, key, val), RET_SUCCESS);
    }
    
    // Verify all values
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        
        void* value = nullptr;
        ASSERT_EQ(TCommonMap_get(handle, key, &value), RET_SUCCESS);
        ASSERT_NE(value, nullptr);
        EXPECT_EQ(*static_cast<int*>(value), static_cast<int>(i));
    }
    
    ASSERT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

TEST(CommonMapStressTest, InsertRemovePattern) {
    TCommonMapHandle_t handle = 0;
    ASSERT_EQ(TCommonMap_open(&handle), RET_SUCCESS);
    
    const size_t count = 500;
    
    // Insert
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        int* val = static_cast<int*>(malloc(sizeof(int)));
        *val = static_cast<int>(i);
        ASSERT_EQ(TCommonMap_add(handle, key, val), RET_SUCCESS);
    }
    
    // Remove every other key
    for (size_t i = 0; i < count; i += 2) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        ASSERT_EQ(TCommonMap_remove(handle, key), RET_SUCCESS);
    }
    
    // Verify remaining
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        
        void* value = nullptr;
        int result = TCommonMap_get(handle, key, &value);
        
        if (i % 2 == 0) {
            EXPECT_EQ(result, RET_OUT_OF_RANGE);  // Removed
        } else {
            ASSERT_EQ(result, RET_SUCCESS);
            EXPECT_EQ(*static_cast<int*>(value), static_cast<int>(i));
        }
    }
    
    ASSERT_EQ(TCommonMap_close(&handle), RET_SUCCESS);
}

// ============================================================================
// JSON Value Stress Tests
// ============================================================================

TEST(JsonValueStressTest, DeepNesting_100Levels) {
    // Create: { "level0": { "level1": { ... { "value": 42 } } } }
    TJsonValue_t* root = nullptr;
    TJsonValue_createNull(&root);
    
    TJsonValue_t* current = root;
    const int depth = 100;
    
    for (int i = 0; i < depth; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "level_%d", i);
        
        TJsonValue_t* inner = nullptr;
        TJsonValue_createNull(&inner);
        TJsonValue_addValueToObject(current, key, inner);
        current = TJsonValue_member(current, key);
        ASSERT_NE(current, nullptr);
    }
    
    // Set final value
    TJsonValue_addIntegerToObject(current, "value", 42);
    
    // Navigate to value
    TJsonValue_t* value_node = root;
    for (int i = 0; i < depth; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "level_%d", i);
        value_node = TJsonValue_member(value_node, key);
        ASSERT_NE(value_node, nullptr);
    }
    value_node = TJsonValue_member(value_node, "value");
    
    ASSERT_NE(value_node, nullptr);
    EXPECT_EQ(TJsonValue_asInteger(value_node), 42);
    
    deleteValue(&root);
}

TEST(JsonValueStressTest, LargeArray_10000Elements) {
    TJsonValue_t* arr = nullptr;
    TJsonValue_createNull(&arr);
    
    const size_t count = 10000;
    
    for (size_t i = 0; i < count; i++) {
        ASSERT_EQ(TJsonValue_addIntegerToArray(arr, static_cast<long>(i)), RET_SUCCESS);
    }
    
    EXPECT_EQ(TJsonValue_size(arr), count);
    
    // Verify first and last elements
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 0), 0);
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, count - 1), static_cast<long>(count - 1));
    
    // Verify random elements
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 5000), 5000);
    EXPECT_EQ(TJsonValue_itemAsInteger(arr, 9999), 9999);
    
    deleteValue(&arr);
}

TEST(JsonValueStressTest, ObjectWith1000Members) {
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    const size_t count = 1000;
    
    for (size_t i = 0; i < count; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "key_%zu", i);
        ASSERT_EQ(TJsonValue_addIntegerToObject(obj, key, static_cast<long>(i)), RET_SUCCESS);
    }
    
    EXPECT_EQ(TJsonValue_size(obj), count);
    
    // Verify some members
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(obj, "key_0")), 0);
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(obj, "key_500")), 500);
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(obj, "key_999")), 999);
    
    deleteValue(&obj);
}

TEST(JsonValueStressTest, CloneDeepStructure) {
    // Create complex nested structure
    TJsonValue_t* root = nullptr;
    TJsonValue_createNull(&root);
    
    // Add arrays and objects
    for (int i = 0; i < 10; i++) {
        TJsonValue_t* arr = nullptr;
        TJsonValue_createNull(&arr);
        
        for (int j = 0; j < 10; j++) {
            TJsonValue_t* obj = nullptr;
            TJsonValue_createNull(&obj);
            TJsonValue_addIntegerToObject(obj, "value", i * 10 + j);
            TJsonValue_addValueToArray(arr, obj);
        }
        
        char key[32];
        std::snprintf(key, sizeof(key), "array_%d", i);
        TJsonValue_addValueToObject(root, key, arr);
    }
    
    // Clone
    TJsonValue_t* clone = nullptr;
    ASSERT_EQ(TJsonValue_clone(root, &clone), RET_SUCCESS);
    
    // Verify clone
    for (int i = 0; i < 10; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "array_%d", i);
        TJsonValue_t* arr = TJsonValue_member(clone, key);
        ASSERT_NE(arr, nullptr);
        
        for (int j = 0; j < 10; j++) {
            TJsonValue_t* obj = TJsonValue_item(arr, j);
            ASSERT_NE(obj, nullptr);
            TJsonValue_t* val = TJsonValue_member(obj, "value");
            ASSERT_NE(val, nullptr);
            EXPECT_EQ(TJsonValue_asInteger(val), i * 10 + j);
        }
    }
    
    deleteValue(&root);
    deleteValue(&clone);
}

// ============================================================================
// JSON Writer Stress Tests
// ============================================================================

TEST(JsonWriterStressTest, StringifyLargeObject) {
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 5;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* obj = nullptr;
    TJsonValue_createNull(&obj);
    
    // Add 1000 members
    for (int i = 0; i < 1000; i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "property_%d", i);
        TJsonValue_addIntegerToObject(obj, key, i);
    }
    
    char* text = nullptr;
    auto start = std::chrono::high_resolution_clock::now();
    ASSERT_EQ(TJsonWriter_stringify(writer, obj, &text), RET_SUCCESS);
    auto end = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    // Should complete in reasonable time (< 5 seconds)
    EXPECT_LT(duration.count(), 5000);
    ASSERT_NE(text, nullptr);
    
    // Verify output size
    std::string output(text);
    EXPECT_GT(output.size(), 10000U);
    EXPECT_NE(output.find("\"property_0\""), std::string::npos);
    EXPECT_NE(output.find("\"property_999\""), std::string::npos);
    
    std::free(text);
    deleteValue(&obj);
    ASSERT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
}

TEST(JsonWriterStressTest, SaveLargeArrayToFile) {
    const fs::path path = fs::temp_directory_path() / "unit_test_large_array.json";
    
    TJsonWriterOpenParam_t open_param = {};
    open_param.elementNumberPerLine = 10;
    TJsonWriterHandle_t writer = 0;
    ASSERT_EQ(TJsonWriter_open(&open_param, &writer), RET_SUCCESS);
    
    TJsonValue_t* arr = nullptr;
    TJsonValue_createNull(&arr);
    
    // Add 5000 elements
    for (int i = 0; i < 5000; i++) {
        TJsonValue_addIntegerToArray(arr, i);
    }
    
    auto start = std::chrono::high_resolution_clock::now();
    ASSERT_EQ(TJsonWriter_save(writer, arr, path.c_str()), RET_SUCCESS);
    auto end = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    // Should complete in reasonable time
    EXPECT_LT(duration.count(), 5000);
    
    // Verify file exists and has content
    EXPECT_TRUE(fs::exists(path));
    EXPECT_GT(fs::file_size(path), 10000U);
    
    deleteValue(&arr);
    ASSERT_EQ(TJsonWriter_close(&writer), RET_SUCCESS);
    
    std::error_code ec;
    fs::remove(path, ec);
}

// ============================================================================
// JSON Reader Stress Tests
// ============================================================================

TEST(JsonReaderStressTest, ParseLargeFile) {
    const fs::path path = fs::temp_directory_path() / "unit_test_large_parse.json";
    
    // Create large JSON file
    {
        std::ofstream out(path);
        out << "{\n";
        for (int i = 0; i < 1000; i++) {
            out << "  \"key_" << i << "\": " << i;
            if (i < 999) out << ",";
            out << "\n";
        }
        out << "}\n";
    }
    
    TJsonReaderHandle_t reader = 0;
    ASSERT_EQ(TJsonReader_open(&reader), RET_SUCCESS);
    
    TJsonValue_t* root = nullptr;
    auto start = std::chrono::high_resolution_clock::now();
    ASSERT_EQ(TJsonReader_load(reader, path.c_str(), &root), RET_SUCCESS);
    auto end = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    // Should complete in reasonable time
    EXPECT_LT(duration.count(), 5000);
    
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(TJsonValue_size(root), 1000U);
    
    // Verify some values
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(root, "key_0")), 0);
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(root, "key_500")), 500);
    EXPECT_EQ(TJsonValue_asInteger(TJsonValue_member(root, "key_999")), 999);
    
    deleteValue(&root);
    ASSERT_EQ(TJsonReader_close(&reader), RET_SUCCESS);
    
    std::error_code ec;
    fs::remove(path, ec);
}

// ============================================================================
// Semaphore Stress Tests
// ============================================================================

TEST(CommonSemaphoreStressTest, PostWait1000Times) {
    TCommonSemaphoreOpenParam_t open_param = {};
    open_param.value = 0;
    
    TCommonSemaphoreHandle_t handle = 0;
    ASSERT_EQ(TCommonSemaphore_open(&open_param, &handle), RET_SUCCESS);
    
    const int count = 1000;
    
    for (int i = 0; i < count; i++) {
        ASSERT_EQ(TCommonSemaphore_post(handle), RET_SUCCESS);
        EXPECT_EQ(TCommonSemaphore_waitTimeout(handle, 1000), RET_SUCCESS);
    }
    
    ASSERT_EQ(TCommonSemaphore_close(&handle), RET_SUCCESS);
}

TEST(CommonSemaphoreStressTest, AccumulateCount) {
    TCommonSemaphoreOpenParam_t open_param = {};
    open_param.value = 0;
    
    TCommonSemaphoreHandle_t handle = 0;
    ASSERT_EQ(TCommonSemaphore_open(&open_param, &handle), RET_SUCCESS);
    
    // Post 100 times without waiting
    for (int i = 0; i < 100; i++) {
        ASSERT_EQ(TCommonSemaphore_post(handle), RET_SUCCESS);
    }
    
    // Now wait 100 times
    for (int i = 0; i < 100; i++) {
        EXPECT_EQ(TCommonSemaphore_waitTimeout(handle, 100), RET_SUCCESS);
    }
    
    // Next wait should timeout
    EXPECT_EQ(TCommonSemaphore_waitTimeout(handle, 10), RET_TIME_OUT);
    
    ASSERT_EQ(TCommonSemaphore_close(&handle), RET_SUCCESS);
}

// ============================================================================
// Multi-threaded Stress Test (if threading is available)
// ============================================================================

TEST(CommonDQueueStressTest, ConcurrentPushPop) {
    TCommonDQueueHandle_t handle = 0;
    ASSERT_EQ(TCommonDQueue_open(nullptr, &handle), RET_SUCCESS);
    
    const int per_thread = 100;
    const int num_threads = 4;
    
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    
    std::atomic<int> produced{0};
    std::atomic<int> consumed{0};
    
    // Start producer threads
    for (int t = 0; t < num_threads; t++) {
        producers.emplace_back([&, t]() {
            for (int i = 0; i < per_thread; i++) {
                void* ptr = malloc(sizeof(int));
                *static_cast<int*>(ptr) = t * 1000 + i;
                TCommonDQueue_pushBack(handle, &ptr);
                produced++;
            }
        });
    }
    
    // Start consumer threads
    for (int t = 0; t < num_threads; t++) {
        consumers.emplace_back([&]() {
            for (int i = 0; i < per_thread; i++) {
                void* popped = nullptr;
                while (TCommonDQueue_popFront(handle, &popped) != RET_SUCCESS) {
                    std::this_thread::yield();
                }
                free(popped);
                consumed++;
            }
        });
    }
    
    // Wait for all threads
    for (auto& t : producers) t.join();
    for (auto& t : consumers) t.join();
    
    EXPECT_EQ(produced.load(), num_threads * per_thread);
    EXPECT_EQ(consumed.load(), num_threads * per_thread);
    
    ASSERT_EQ(TCommonDQueue_close(&handle), RET_SUCCESS);
}
