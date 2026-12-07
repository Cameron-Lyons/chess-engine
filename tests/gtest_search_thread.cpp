#include "utils/SearchThread.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

TEST(SearchThread, DefaultStackBytesIsEightMiB) {
    static_assert(kSearchThreadStackBytes == 8ULL * 1024ULL * 1024ULL);
    EXPECT_EQ(kSearchThreadStackBytes, 8ULL * 1024ULL * 1024ULL);
}

TEST(SearchThread, StartUsesSharedDefaultWithoutExplicitStackArg) {
    std::atomic<bool> ran{false};
    SearchThread thread;
    ASSERT_EQ(thread.start([&ran]() {
        ran.store(true, std::memory_order_release);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }),
              0);
    thread.join();
    EXPECT_TRUE(ran.load(std::memory_order_acquire));
}
