/*
 * Copyright 2026 Danielle Hutzley
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may not
 * use this file except in compliance with the License. You may obtain a copy of
 * the License at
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
#include <array>
#include <cstddef>
#include <expected>
#include <format>
#include <initializer_list>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include <cs2lib/adaptor.hpp>
#include <cs2lib/list.hpp>
#include <cs2lib/util.hpp>

#ifndef HUTZDOG_CS2_ASSIGN_WEEK12_PROBLEME1
#define HUTZDOG_CS2_ASSIGN_WEEK12_PROBLEME1

namespace hutzdog_cs2_week12 {

///
/// An adjacency-matrix map
///
template <std::size_t N> class Graph {
  public:
    ///
    /// A view into one edge
    ///
    class EdgeView {
      public:
        constexpr EdgeView(bool &begin, bool &end) : begin{begin}, end{end} {}

        constexpr auto operator->() const -> const bool * {
            return &this->begin;
        }

        constexpr auto operator*() const -> const bool & { return this->begin; }

        // The safe bool idiom doesn't actually apply here, as we want it to
        // effectively BE a boolean type.
        [[nodiscard]] constexpr operator bool() const { return this->begin; }

        // Yes, I actually found a use for this dumbass operator being separate
        constexpr auto operator=(bool other) -> EdgeView & {
            this->begin = other;
            this->end = other;
            return *this;
        }

      private:
        bool &begin;
        bool &end;
    };

    constexpr Graph() = default;

    constexpr Graph(
        std::initializer_list<std::pair<std::size_t, std::size_t>> data)
        : Graph() {
        for (const auto &[begin, end] : data) {
            (*this)[begin, end] = true;
        }
    }

    template <class Self>
    constexpr auto operator[](this Self &self, std::size_t begin,
                              std::size_t end)
        -> cs2_lib::util::CopyConst<Self, EdgeView> {
        return EdgeView{self.data[(begin * N) + end],
                        self.data[(end * N) + begin]};
    }

    template <class Self>
    [[nodiscard]] constexpr auto get_adjacency_for(this Self &self,
                                                   std::size_t index)
        -> std::span<
            std::conditional_t<std::is_const_v<Self>, const bool, bool>, N> {
        return std::span<
            std::conditional_t<std::is_const_v<Self>, const bool, bool>, N>{
            self.data | std::views::drop(index * N) | std::views::take(N)};
    }

    [[nodiscard]] constexpr auto neighbors(std::size_t index) const
        -> std::vector<int> {
        std::span span = this->get_adjacency_for(index);
        return std::ranges::to<std::vector<int>>(
            std::views::zip(std::views::iota(0), span) |
            std::views::filter(
                [](const auto &item) -> bool { return std::get<1>(item); }) |
            std::views::transform(
                [](auto item) -> std::size_t { return std::get<0>(item); }));
    }

    // This exists to allow for static range checking, increasing safe usages
    template <std::size_t Start>
    [[nodiscard]] constexpr auto dfs() const -> std::array<bool, N>
        requires(N > Start)
    {
        return this->dfs_unchecked(Start);
    }

    [[nodiscard]] constexpr auto dfs(std::size_t start) const
        -> std::expected<std::array<bool, N>, std::out_of_range> {
        if (start >= N) {
            return std::out_of_range{std::format(
                "Index {} out of range for graph of size {}", start, N)};
        }

        return this->dfs_unchecked(start);
    }

  private:
    std::array<bool, cs2_lib::util::pow(N, 2)> data{false};

    constexpr auto dfs_unchecked(std::size_t start) const
        -> std::array<bool, N> {
        std::array<bool, N> visited{};

        cs2_lib::adaptor::Stack<cs2_lib::list::List<std::size_t>> stack;

        for (std::optional elt = start; elt != std::nullopt;
             elt = stack.pop()) {
            if (visited[elt.value()]) {
                continue;
            }
            visited[elt.value()] = true;
            for (std::size_t neighbor : this->neighbors(elt.value())) {
                if (visited[neighbor] != 0) {
                    continue;
                }
                stack.push(neighbor);
            }
        }

        return visited;
    }
};

} // namespace hutzdog_cs2_week12

#endif // HUTZDOG_CS2_ASSIGN_WEEK12_PROBLEME1
