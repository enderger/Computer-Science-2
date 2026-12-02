/*
 * Copyright 2026 Danielle Hutzley
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// BEGIN AI CODE
// Written by Claude (AI) on 2026-12-01 at Danielle's request: the non-core
// Stack tests. The core semantic tests live in adaptor.cpp.
//
// [[maybe_unused]] marks variables that are only read inside CHECKs, which
// compile away under DOCTEST_CONFIG_DISABLE (clang -Werror).

#include <cs2lib/adaptor.hpp>
#include <cs2lib/list.hpp>

#include <doctest/doctest.h>

#include <array>
#include <deque>
#include <forward_list>
#include <functional>
#include <list>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

// NOLINTBEGIN(readability-magic-numbers)

namespace {
using cs2_lib::adaptor::Stack;
using cs2_lib::list::List;

/// True when Stack<C> is a valid type, i.e. C satisfies StackSequence.
template <class C>
concept Stackable = requires { typename Stack<C>; };

///
/// Element that counts copies, to prove the stack moves where it can.
///
struct Counted {
    static inline int copies = 0;

    int value;

    explicit Counted(int value_) : value{value_} {}
    Counted(const Counted &other) : value{other.value} { ++copies; }
    Counted(Counted &&other) noexcept : value{other.value} {}
    auto operator=(const Counted &other) -> Counted & {
        this->value = other.value;
        ++copies;
        return *this;
    }
    auto operator=(Counted &&other) noexcept -> Counted & {
        this->value = other.value;
        return *this;
    }
    ~Counted() = default;
};

// ---- Which end each container uses, decided by the concepts ----

// Singly linked: front only (no pop_back), so the front is used.
static_assert(Stack<List<int>>::uses_front);
static_assert(!Stack<List<int>>::uses_back);
static_assert(Stack<std::forward_list<int>>::uses_front);

// Back only: the back is used.
static_assert(!Stack<std::vector<int>>::uses_front);
static_assert(Stack<std::vector<int>>::uses_back);

// Both ends available: the front wins, and exactly one end is chosen.
static_assert(Stack<std::deque<int>>::uses_front);
static_assert(!Stack<std::deque<int>>::uses_back);
static_assert(Stack<std::list<int>>::uses_front);
static_assert(!Stack<std::list<int>>::uses_back);

// Neither end can push and pop: Stack rejects the container outright.
static_assert(!Stackable<std::set<int>>);
static_assert(!Stackable<std::array<int, 4>>);
static_assert(Stackable<List<int>>);

// const peek() hands out const references; non-const peek() mutable ones.
static_assert(
    std::is_same_v<decltype(std::declval<const Stack<List<int>> &>().peek()),
                   std::optional<std::reference_wrapper<const int>>>);
static_assert(
    std::is_same_v<decltype(std::declval<Stack<List<int>> &>().peek()),
                   std::optional<std::reference_wrapper<int>>>);
static_assert(std::is_same_v<
              decltype(std::declval<const Stack<std::vector<int>> &>().peek()),
              std::optional<std::reference_wrapper<const int>>>);

// emplace() returns a reference to the new top, whatever the container.
static_assert(std::is_same_v<
              decltype(std::declval<Stack<List<int>> &>().emplace(1)), int &>);
static_assert(
    std::is_same_v<
        decltype(std::declval<Stack<std::vector<int>> &>().emplace(1)), int &>);

// Move-only element types are supported; the stack itself is then move-only.
static_assert(Stackable<List<std::unique_ptr<int>>>);
static_assert(!std::copy_constructible<Stack<List<std::unique_ptr<int>>>>);
static_assert(std::movable<Stack<List<std::unique_ptr<int>>>>);

} // namespace

///
/// Compile-time tests: checked by static_assert (so any undefined behaviour
/// is a compile error) and again at runtime under the sanitizers.
///
namespace stack_constexpr_test {
using cs2_lib::adaptor::Stack;
using cs2_lib::list::List;

template <class C> constexpr auto lifo_order() -> bool {
    Stack<C> stack;
    stack.push(1);
    stack.emplace(2);
    stack.push(3);
    const auto first = stack.pop();
    const auto second = stack.pop();
    const auto third = stack.pop();
    const auto none = stack.pop();
    return first == 3 && second == 2 && third == 1 && !none.has_value() &&
           stack.empty() && !stack.peek().has_value();
}

constexpr auto write_through_peek() -> bool {
    Stack<List<int>> stack;
    stack.push(1);
    stack.peek()->get() = 7;
    int &top = stack.emplace(8);
    top = 9;
    return stack.pop() == 9 && stack.pop() == 7;
}

static_assert(lifo_order<List<int>>());
static_assert(lifo_order<std::vector<int>>());
static_assert(write_through_peek());
} // namespace stack_constexpr_test

TEST_SUITE("stack (non-core)") {

    TEST_CASE("compile-time tests also pass at runtime") {
        CHECK(stack_constexpr_test::lifo_order<List<int>>());
        CHECK(stack_constexpr_test::lifo_order<std::vector<int>>());
        CHECK(stack_constexpr_test::write_through_peek());
    }

    TEST_CASE_TEMPLATE("LIFO order and empty behaviour on every container",
                       Coll, List<int>, std::vector<int>, std::deque<int>,
                       std::list<int>, std::forward_list<int>) {
        Stack<Coll> stack;
        CHECK(stack.empty());
        // On an empty stack nothing reaches the container's front()/back(),
        // which would be undefined behaviour for the std containers.
        CHECK_FALSE(stack.pop().has_value());
        CHECK_FALSE(stack.peek().has_value());

        constexpr int COUNT = 1000;
        for (int idx = 0; idx < COUNT; ++idx) {
            if (idx % 2 == 0) {
                stack.push(idx);
            } else {
                stack.emplace(idx);
            }
        }
        CHECK(stack.peek()->get() == COUNT - 1);

        bool in_order = true;
        for (int expected = COUNT - 1; expected >= 0; --expected) {
            const std::optional<int> popped = stack.pop();
            in_order = in_order && popped == expected;
        }
        CHECK(in_order);
        CHECK(stack.empty());
        CHECK_FALSE(stack.pop().has_value());

        stack.push(42); // reusable after being emptied
        CHECK(stack.peek()->get() == 42);
    }

    TEST_CASE_TEMPLATE("fuzz: random operations match a vector model", Coll,
                       List<int>, std::vector<int>, std::deque<int>,
                       std::forward_list<int>) {
        // The model's back is the top of the stack. The seed is fixed so a
        // failure reproduces.
        std::mt19937 rng(20261201); // NOLINT(cert-msc32-c,cert-msc51-cpp)
        Stack<Coll> stack;
        std::vector<int> model;

        for (int step = 0; step < 20'000; ++step) {
            const int value = static_cast<int>(rng() % 1000);
            switch (rng() % 5) {
            case 0:
                stack.push(value);
                model.push_back(value);
                break;
            case 1:
                stack.emplace(value);
                model.push_back(value);
                break;
            case 2:
            case 3: {
                const std::optional<int> popped = stack.pop();
                const bool matches = model.empty() ? !popped.has_value()
                                                   : popped == model.back();
                if (!matches) {
                    INFO("step ", step, ": pop returned the wrong value");
                    REQUIRE(matches);
                }
                if (!model.empty()) {
                    model.pop_back();
                }
                break;
            }
            default: // write through peek()
                if (!model.empty()) {
                    stack.peek()->get() = value;
                    model.back() = value;
                }
                break;
            }

            const bool consistent =
                stack.empty() == model.empty() &&
                (model.empty() || stack.peek()->get() == model.back());
            if (!consistent) {
                INFO("step ", step,
                     ": top or emptiness differs from the model");
                REQUIRE(consistent);
            }
        }
        CHECK(stack.empty() == model.empty());
    }

    TEST_CASE_TEMPLATE("move-only elements", Coll, List<std::unique_ptr<int>>,
                       std::vector<std::unique_ptr<int>>,
                       std::deque<std::unique_ptr<int>>) {
        Stack<Coll> stack;
        stack.push(std::make_unique<int>(1));
        stack.emplace(std::make_unique<int>(2));
        CHECK(*stack.peek()->get() == 2);

        stack.peek()->get() = std::make_unique<int>(3); // replace the top
        std::optional<std::unique_ptr<int>> popped = stack.pop();
        REQUIRE(popped.has_value());
        CHECK(**popped == 3);
        CHECK(**stack.pop() == 1);
        CHECK(stack.empty());

        Stack<Coll> first;
        first.push(std::make_unique<int>(5));
        Stack<Coll> second(std::move(first));
        CHECK(*second.peek()->get() == 5);
    }

    TEST_CASE_TEMPLATE("push, emplace and pop move instead of copying", Coll,
                       List<Counted>, std::vector<Counted>,
                       std::deque<Counted>) {
        Stack<Coll> stack;
        Counted::copies = 0;

        stack.push(Counted{1}); // rvalue argument: moved in
        stack.emplace(2);       // constructed in place
        Counted lvalue{3};
        stack.push(std::move(lvalue)); // explicitly moved in
        CHECK(Counted::copies == 0);

        // pop() moves the top out of the container.
        CHECK(stack.pop()->value == 3);
        CHECK(stack.pop()->value == 2);
        CHECK(stack.pop()->value == 1);
        CHECK(Counted::copies == 0);

        // Pushing an lvalue makes exactly the one copy into the parameter.
        [[maybe_unused]] const Counted kept{4};
        stack.push(kept);
        CHECK(Counted::copies == 1);
        CHECK(kept.value == 4);
    }

    TEST_CASE("emplace forwards several arguments and returns the new top") {
        Stack<List<std::pair<int, int>>> pairs;
        [[maybe_unused]] std::pair<int, int> &top = pairs.emplace(1, 2);
        CHECK(top == std::pair{1, 2});
        CHECK(&top == &pairs.peek()->get());

        Stack<std::vector<std::pair<int, int>>> back_pairs;
        [[maybe_unused]] std::pair<int, int> &back_top =
            back_pairs.emplace(3, 4);
        CHECK(back_top == std::pair{3, 4});
        CHECK(&back_top == &back_pairs.peek()->get());
    }

    TEST_CASE("copies are independent") {
        Stack<List<int>> original;
        original.push(1);
        original.push(2);

        Stack<List<int>> copy(original);
        copy.peek()->get() = 20;
        CHECK(original.peek()->get() == 2);
        CHECK(copy.peek()->get() == 20);

        Stack<List<int>> assigned;
        assigned.push(9);
        assigned = original;
        CHECK(assigned.pop() == 2);
        CHECK(assigned.pop() == 1);
        CHECK(assigned.empty());
        CHECK(original.pop() == 2); // original untouched by either copy
    }

    TEST_CASE("const stacks can be inspected but give const access") {
        Stack<std::vector<int>> stack;
        stack.push(5);
        [[maybe_unused]] const Stack<std::vector<int>> &view = stack;
        CHECK_FALSE(view.empty());
        CHECK(view.peek()->get() == 5);
        CHECK(&view.peek()->get() == &stack.peek()->get());
    }

} // TEST_SUITE

// NOLINTEND(readability-magic-numbers)
// END AI CODE
