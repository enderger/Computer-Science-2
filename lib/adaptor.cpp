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
// Stack (and maybe later queue) testing
#include <cs2lib/adaptor.hpp>
#include <cs2lib/list.hpp>
#include <doctest/doctest.h>

using namespace cs2_lib;

TEST_SUITE("test the stack") {
    TEST_CASE_TEMPLATE("basic usage", Coll, cs2_lib::list::List<int>,
                       std::vector<int>) {
        adaptor::Stack<Coll> data{};
        data.emplace(1);
        data.push(2);
        CHECK(data.peek() == 2);
        CHECK(data.pop() == 2);
        CHECK(data.peek() == 1);

        CHECK_FALSE(data.empty());
        data.pop();
        CHECK(data.empty());
        CHECK(data.pop() == std::nullopt);
        CHECK(data.peek() == std::nullopt);
    }
}
