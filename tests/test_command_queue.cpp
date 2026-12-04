#include <doctest/doctest.h>

#include "core/CommandQueue.hpp"

#include <atomic>
#include <thread>
#include <vector>

using namespace trainer;

TEST_CASE("queue: rejects when not accepting (default)") {
    CommandQueue q;
    CHECK_FALSE(q.push({}));
    CHECK(q.droppedCount() == 1);
}

TEST_CASE("queue: bounded capacity / overflow policy rejects newest") {
    CommandQueue q(3);
    q.setAccepting(true);
    CHECK(q.push({}));
    CHECK(q.push({}));
    CHECK(q.push({}));
    CHECK_FALSE(q.push({}));
    CHECK(q.size() == 3);
}

TEST_CASE("queue: status lifecycle pending -> running -> success/failed") {
    CommandQueue q;
    q.setAccepting(true);
    auto a = *q.push(Command{.type = CommandType::RepairVehicle});
    auto b = *q.push(Command{.type = CommandType::HealPlayer});
    CHECK(q.result(a)->status == CommandStatus::Pending);
    auto batch = q.drain(1);
    REQUIRE(batch.size() == 1);
    CHECK(batch[0].id == a);
    CHECK(q.result(a)->status == CommandStatus::Running);
    q.complete(a, false, "not in a vehicle");
    CHECK(q.result(a)->status == CommandStatus::Failed);
    CHECK(q.result(a)->message == "not in a vehicle");
    CHECK(q.result(a)->type == CommandType::RepairVehicle);
    q.drain();
    q.complete(b, true, "ok");
    CHECK(q.latest()->id == b);
    CHECK(q.latest()->status == CommandStatus::Success);
}

TEST_CASE("queue: history is bounded") {
    CommandQueue q(100, 5);
    q.setAccepting(true);
    for (int i = 0; i < 20; ++i) q.push({});
    CHECK(q.history().size() == 5);
}

TEST_CASE("queue: concurrent producers, single consumer, no loss") {
    CommandQueue q(100000, 8);
    q.setAccepting(true);
    std::atomic<int> accepted{0};
    std::vector<std::thread> producers;
    for (int t = 0; t < 4; ++t)
        producers.emplace_back([&] {
            for (int i = 0; i < 2000; ++i)
                if (q.push({})) ++accepted;
        });
    int consumed = 0;
    std::atomic<bool> done{false};
    std::thread consumer([&] {
        while (!done || q.size() > 0) {
            for (auto& c : q.drain(64)) {
                q.complete(c.id, true, {});
                ++consumed;
            }
        }
    });
    for (auto& p : producers) p.join();
    done = true;
    consumer.join();
    CHECK(accepted == 8000);
    CHECK(consumed == 8000);
}
