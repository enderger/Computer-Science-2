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
#ifndef HUTZDOG_CS2_ASSIGN_WEEK11_PROBLEME1
#define HUTZDOG_CS2_ASSIGN_WEEK11_PROBLEME1

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <initializer_list>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <cs2lib/hash.hpp>

namespace hutzdog_cs2_week11 {
template <class F>
concept HashFunction =
    std::regular_invocable<F, const std::string_view> &&
    std::same_as<std::invoke_result_t<F, std::string_view>, std::size_t>;

template <HashFunction H> struct bad_hash {
    H &hash; // NOLINT

    constexpr bad_hash(H &hash) : hash{hash} {}

    constexpr auto operator()(std::string_view data) const -> std::size_t {
        return this->hash(data) % 3;
    }
};

template <class K, class V,
          HashFunction auto H =
              bad_hash<decltype(cs2_lib::knr_hash)>(cs2_lib::knr_hash)>
    requires std::convertible_to<K, std::string_view> &&
             std::equality_comparable<K> && std::copy_constructible<K>
class HashMap {
  public:
    constexpr HashMap() : values(this->bucket_count) {}

    constexpr HashMap(std::initializer_list<std::pair<K, V>> init)
        requires std::copy_constructible<V>
        : HashMap{} {
        if (init.size() > this->bucket_count) {
            throw std::logic_error("Attempted to create oversized HashMap");
        }

        for (auto &[key, value] : init) {
            this->insert(key, value);
        }
    }

    template <class VRef>
    constexpr auto insert(const K &key, VRef &&value)
        -> std::pair<std::reference_wrapper<V>, bool>
        requires std::constructible_from<VRef &&> || std::copy_constructible<V>
    {
        Entry entry = this->find_entry(key);

        if (entry.index == std::string::npos) {
            throw std::runtime_error("Out of room");
        }

        if (entry.data) {
            auto &[_, currentValue] = entry.data.value();
            return {currentValue, false};
        }

        auto &slot =
            this->values[entry.index].emplace(key, std::forward<VRef>(value));
        return {slot.second, true};
    }

    template <class Self>
    [[nodiscard]] constexpr auto get(this Self &self, const K &key)
        -> std::optional<std::reference_wrapper<
            std::conditional_t<std::is_const_v<Self>, const V, V>>> {
        std::optional data = self.find_entry(key).data;
        if (!data) {
            return std::nullopt;
        }
        return data->second;
    }

    [[nodiscard]] constexpr auto contains(const K &key) const -> bool {
        return this->find_entry(key).data.has_value();
    }

    constexpr auto remove(const K &key)
        -> std::conditional_t<std::is_move_constructible_v<V>, std::optional<V>,
                              bool> {
        Entry entry = this->find_entry(key);

        if (!entry.data) {
            if constexpr (std::is_move_constructible_v<V>) {
                return std::nullopt;
            } else {
                return false;
            }
        }

        if constexpr (std::is_move_constructible_v<V>) {
            const V value = std::move(entry.data->second);
            this->values[entry.index].reset();
            return std::move(value);
        } else {
            this->values[entry.index].reset();
            return true;
        }
    }

    constexpr auto operator==(const HashMap &other) const -> bool
        requires std::equality_comparable<V>
    {
        if (this->bucket_count != other.bucket_count) {
            return false;
        }

        // Yes this is inefficient, but this is only used for debug purposes.
        for (auto &data : this->values) {
            if (data.has_value()) {
                auto &[key, value] = data.value();
                if (!other.contains(key) || other.get(key) != value) {
                    return false;
                }
            }
        }

        for (auto &data : other.values) {
            if (data.has_value()) {
                if (!this->contains(data->first)) {
                    return false;
                }
            }
        }

        return true;
    }

    friend auto operator<<(std::ostream &ost, const HashMap &map)
        -> std::ostream &
        requires std::formattable<V, char>
    {
        ost << "(HashMap";
        for (const std::optional<std::pair<K, V>> &entry : map.values) {
            if (entry.has_value()) {
                ost << std::format(" ({} . {})", entry->first, entry->second);
            }
        }
        ost << ")";
        return ost;
    }

  private:
    std::size_t bucket_count{17};
    std::vector<std::optional<std::pair<K, V>>> values;

    template <bool Const> struct Entry {
        std::size_t index;
        std::optional<std::pair<
            std::reference_wrapper<std::conditional_t<Const, const K, K>>,
            std::reference_wrapper<std::conditional_t<Const, const V, V>>>>
            data;
    };

    template <class Self>
    constexpr auto find_entry(this Self &self, const K &key)
        -> Entry<std::is_const_v<Self>> {
        std::size_t index{H(key)};
        std::size_t last_valid_index{(index != 0) ? index - 1
                                                  : self.bucket_count};
        for (; self.values[index]; index = (index + 1) % self.bucket_count) {
            if (self.values[index]->first == key) {
                return {.index = index,
                        .data = {{self.values[index]->first,
                                  self.values[index]->second}}};
            }
            if (index == last_valid_index) {
                return {.index = std::string::npos, .data = std::nullopt};
            }
        }
        return {.index = index, .data = std::nullopt};
    }
};

} // namespace hutzdog_cs2_week11

#endif // HUTZDOG_CS2_ASSIGN_WEEK11_PROBLEME1
