#pragma once

#include "simulant/simulant.h"
#include "simulant/test.h"

#include "simulant/threads/future.h"

namespace {

using namespace smlt;
using namespace smlt::thread;

class ThreadTests : public smlt::test::SimulantTestCase {
public:
    void test_join_wipes_thread_id() {
        thread::Thread thread([]() {});
        assert_not_equal(thread.id(), 0u);
        thread.join();
        assert_equal(thread.id(), 0u);
    }

    void test_async() {
        auto func_argless = []() -> int {
            return 1;
        };

        auto func = [](int arg) -> int {
            return arg + 1;
        };

        auto except = []() -> int {
            throw std::runtime_error("Error!");
        };

        auto promise = async(func_argless);

        assert_true(promise.wait_for(std::chrono::seconds(10)) ==
                    FutureStatus::ready);
        assert_equal(1, promise.get());

        promise = async(func, 1);

        assert_true(promise.wait_for(std::chrono::seconds(10)) ==
                    FutureStatus::ready);
        assert_equal(2, promise.get());

        promise = async(except);

        assert_true(promise.wait_for(std::chrono::seconds(10)) ==
                    FutureStatus::ready);
        assert_true(promise.is_failed());
    }
};

}
