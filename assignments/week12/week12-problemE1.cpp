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
 *
 * Generated from template
 */

#include <doctest/doctest.h>

#include "include/week12-problemE1.hpp"

using namespace std::string_view_literals;

// IMPLEMENTATION

// TESTS
// TODO: Implement the tests here
TEST_SUITE("testing the Graph class") {
    using hutzdog_cs2_week12::Graph;

    TEST_CASE("Basic usage") {
        Graph<4> graph{};
        graph[0, 1] = true;
        graph[1, 2] = true;
        graph[2, 3] = true;
        graph[3, 3] = graph[0, 1] && graph[1, 2];
        CHECK(graph[0, 1]);
        CHECK(graph[1, 0]);
        CHECK(!graph[1, 3]);

        CHECK(graph[3, 3]);
        graph[3, 3] = false;
        CHECK(!graph[3, 3]);

        graph[3, 3] = true;
        CHECK(graph.neighbors(3) == std::vector{2, 3});
    }

    TEST_CASE("13.3 Test") {
        [[maybe_unused]] Graph<4> graph{
            std::pair{0, 1}, {0, 2}, {1, 2}, {2, 3}};
        CHECK(graph.neighbors(0) == std::vector{1, 2});
    }

    TEST_CASE("13.4 Test") {
        [[maybe_unused]] Graph<4> graph{std::pair{0, 1}, {0, 2}, {1, 2}};
        CHECK(graph.dfs<0>() == std::array{true, true, true, false});
        CHECK(graph.dfs<3>() == std::array{false, false, false, true});
    }
}
