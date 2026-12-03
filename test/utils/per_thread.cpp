/******************************************************************************
 *                                                                            *
 * Copyright (C) 2025 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "testing.h"
#include "mwr.h"

TEST(per_thread, has_value) {
    mwr::per_thread<int> data;
    EXPECT_FALSE(data.has_value());
    EXPECT_FALSE(data);

    data = 42;
    EXPECT_TRUE(data.has_value());
    EXPECT_TRUE(data);

    data.clear();
    EXPECT_FALSE(data.has_value());
    EXPECT_FALSE(data);
}

TEST(per_thread, this_thread) {
    mwr::per_thread<int> data;
    data = 42;
    EXPECT_EQ(data, data[std::this_thread::get_id()]);
}

TEST(per_thread, structs) {
    struct test_struct {
        std::string s;
        double f;
    };

    mwr::per_thread<test_struct> data;

    data = test_struct{ "hello", 6.7 };
    EXPECT_EQ(data->s, "hello");
    EXPECT_EQ(data->f, 6.7);

    data->s = "world";
    EXPECT_EQ(data->s, "world");
}

TEST(per_thread, threads) {
    mwr::per_thread<int> data;
    auto fn = [&]() {
        data = 0;
        for (int i = 1; i < 100000; i++) {
            EXPECT_EQ(data, i - 1);
            data = i;
        }
    };

    std::thread t1(fn);
    std::thread t2(fn);

    t1.join();
    t2.join();
}

TEST(per_thread, clear_and_reuse) {
    mwr::per_thread<int> data;
    for (int i = 0; i < 1000; i++) {
        data = i;
        EXPECT_TRUE(data.has_value());
        EXPECT_EQ(data, i);
        data.clear();
        EXPECT_FALSE(data.has_value());
    }

    EXPECT_EQ(*data, 0);
    EXPECT_TRUE(data.has_value());
}

TEST(per_thread, const_get_without_value) {
    mwr::per_thread<int> data;
    const auto& cdata = data;
    EXPECT_THROW(cdata.get(), std::out_of_range);
    data = 7;
    data.clear();
    EXPECT_THROW(cdata.get(), std::out_of_range);
}

TEST(per_thread, isolation) {
    mwr::per_thread<int> data;
    std::atomic<bool> failed{ false };
    auto fn = [&](int base) {
        for (int i = 0; i < 200000; i++) {
            if (data.has_value())
                failed = true;
            data = base + i;
            if (data != base + i)
                failed = true;
            data.clear();
        }
    };

    std::thread t1(fn, 0);
    std::thread t2(fn, 1000000);
    std::thread t3(fn, 2000000);
    std::thread t4(fn, 3000000);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    EXPECT_FALSE(failed);
}

TEST(per_thread, explicit_id) {
    mwr::per_thread<int> data;
    std::thread::id other;
    std::thread t([&]() {
        other = std::this_thread::get_id();
        data = 5;
    });
    t.join();

    data = 3;
    EXPECT_EQ(data[other], 5);
    EXPECT_EQ(data[std::this_thread::get_id()], 3);
    EXPECT_TRUE(data.has_value(other));
    data.clear(other);
    EXPECT_FALSE(data.has_value(other));
    EXPECT_TRUE(data.has_value());
}
