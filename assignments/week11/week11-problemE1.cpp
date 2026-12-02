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
#include <format>
#include <string>
#include <string_view>

#include <doctest/doctest.h>

#include "include/week11-problemE1.hpp"

using namespace std::string_literals;
using namespace std::string_view_literals;

// IMPLEMENTATION

// TESTS
// TODO: Implement the tests here
TEST_CASE("testing the HashMap class") {
    using hutzdog_cs2_week11::HashMap;

    SUBCASE("Basic use") {
        HashMap<std::string, int> map{{"two"s, 2}};
        map.insert("one"s, 1);
        REQUIRE(HashMap{std::pair{"one"s, 1}, {"two"s, 2}} == map);
        REQUIRE(HashMap{std::pair{"two"s, 2}, {"one"s, 1}} == map);
        REQUIRE(HashMap{std::pair{"two"s, 2}} != map);

        map.remove("one"s);
        REQUIRE(HashMap{std::pair{"two"s, 2}} == map);
    }
}
