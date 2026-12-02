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
// NOTE: I am using parentheses in some places to initialize. This gets around
//       the messy handling of std::initializer_list with brackets.

#ifndef HUTZDOG_CS2_LIB_LIST
#define HUTZDOG_CS2_LIB_LIST

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <ostream>
#include <ranges>
#include <sstream>
#include <type_traits>
#include <utility>

#include "cs2lib/util.hpp"

namespace cs2_lib::list {

template <class T, cs2_lib::util::Allocator Alloc = std::allocator<T>>
    requires std::default_initializable<Alloc>
class List;

} // namespace cs2_lib::list

namespace cs2_lib::list::_impl {
///
/// A single node in the linked list
///
template <class T, cs2_lib::util::Allocator Alloc = std::allocator<T>>
    requires std::default_initializable<Alloc>
struct Node {
    // Allocator stuff
    using AllocTraits = std::allocator_traits<Alloc>;
    using NodeAlloc = typename AllocTraits::template rebind_alloc<Node>;
    using NodeTraits = typename AllocTraits::template rebind_traits<Node>;

    class Deleter {
      public:
        constexpr Deleter() noexcept = default;
        constexpr explicit Deleter(NodeAlloc alloc) noexcept : alloc{alloc} {}

        constexpr void operator()(Node *ptr) noexcept {
            if (ptr) {
                NodeTraits::destroy(this->alloc, ptr);
                NodeTraits::deallocate(this->alloc, ptr, 1);
            }
        }

      private:
        [[no_unique_address]] NodeAlloc alloc{};
    };

    // Member variables
    // NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
    T element;

    // NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
    std::unique_ptr<Node, Deleter> next{nullptr};

    // Constructors
    template <class... Args>
    constexpr explicit Node(Args &&...args)
        requires std::constructible_from<T, Args...>
        : element(std::forward<Args>(args)...) {}

    constexpr Node(T element_, std::unique_ptr<Node, Deleter> &&next_)
        : element(std::move(element_)), next{std::move(next_)} {}

    // Methods
    template <class Self>
    [[nodiscard]] constexpr auto get_car(this Self &self)
        -> cs2_lib::util::CopyConst<Self, T> & {
        return self.element;
    }

    [[nodiscard]] constexpr auto get_cdr() const -> const Node * {
        return this->next.get();
    }

    template <class... Args>
    constexpr static auto make_node(Alloc alloc,
                                    std::unique_ptr<Node, Deleter> &&next,
                                    Args &&...args)
        -> std::unique_ptr<Node, Deleter>
        requires std::constructible_from<T, Args...>
    {
        NodeAlloc node_alloc{alloc};
        Node *raw_node = NodeTraits::allocate(node_alloc, 1);
        try {
            NodeTraits::construct(node_alloc, raw_node,
                                  std::forward<Args>(args)...);
        } catch (...) {
            NodeTraits::deallocate(node_alloc, raw_node, 1);
            throw;
        }
        raw_node->next = std::move(next);
        return std::unique_ptr<Node, Deleter>(raw_node, Deleter{node_alloc});
    }
};

} // namespace cs2_lib::list::_impl

namespace cs2_lib::list {

///
/// An iterator over a list of nodes
///
template <class T, bool Const = true,
          cs2_lib::util::Allocator Alloc = std::allocator<T>>
class Iterator {
  public:
    using iterator_concept = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;

    constexpr Iterator() = default;
    constexpr Iterator(const Iterator<T, !Const, Alloc> &other)
        requires Const
        : node(other.node) {}

    constexpr auto operator++() -> Iterator & {
        if (this->node == nullptr) {
            throw std::out_of_range("Tried to increment past the end of list");
        }

        this->node = this->node->next.get();
        return *this;
    }

    constexpr auto operator++(int) -> Iterator {
        const Iterator old = *this;
        ++*this;
        return old;
    }

    constexpr auto operator==(const Iterator &iter) const -> bool = default;

    constexpr auto
    operator==([[maybe_unused]] std::default_sentinel_t sentinel) const
        -> bool {
        return this->node == nullptr;
    }

    constexpr auto operator*() const
        -> std::conditional_t<Const, const T &, T &> {
        if (this->node == nullptr) {
            throw std::logic_error(
                "Attempted to dereference past the end of the stream");
        }
        return this->node->element;
    }

  private:
    _impl::Node<T, Alloc> *node{nullptr};

    constexpr explicit Iterator(_impl::Node<T, Alloc> *node) : node{node} {}

    friend class Iterator<T, true, Alloc>;
    friend class List<T, Alloc>;
};
static_assert(std::forward_iterator<Iterator<int>>);
static_assert(std::forward_iterator<Iterator<int, false>>);
static_assert(std::sentinel_for<std::default_sentinel_t, Iterator<int>>);
static_assert(std::convertible_to<Iterator<int, false>, Iterator<int>>);
static_assert(!std::convertible_to<Iterator<int>, Iterator<int, false>>);

///
/// A singly linked list of elements
///
template <class T, cs2_lib::util::Allocator Alloc>
    requires std::default_initializable<Alloc>
class List {
  private:
    using Node = _impl::Node<T, Alloc>;

  public:
    using value_type = T;
    using allocator_type = Alloc;
    using reference = T &;
    using const_reference = const T &;
    using size_type = std::size_t;
    using iterator = Iterator<T, false, Alloc>;
    using const_iterator = Iterator<T, true, Alloc>;

    constexpr List() = default;

    constexpr explicit List(Alloc alloc) : alloc{alloc} {}

    constexpr List(std::initializer_list<T> data, Alloc alloc)
        requires std::copy_constructible<T>
        : List(alloc) {
        std::ranges::for_each(
            data, [this](const auto &item) -> void { this->push_front(item); });
        this->reverse();
    }

    constexpr List(std::initializer_list<T> data)
        requires std::copy_constructible<T>
        : List(data, Alloc{}) {}

    constexpr List(Alloc alloc, std::size_t size, T data)
        requires std::copy_constructible<T>
        : List(alloc) {
        for (std::size_t idx = 0; idx < size; ++idx) {
            this->emplace_back(data);
        }
    }
    constexpr List(std::size_t size, T data) : List({}, size, data) {}

    template <std::ranges::input_range R>
        requires std::constructible_from<T,
                                         std::ranges::range_reference_t<R>> &&
                 std::move_constructible<T>
    constexpr List([[maybe_unused]] std::from_range_t from_range, R &&range)
        : List() {
        for (auto &&item : range) {
            this->emplace_back(std::forward<decltype(item)>(item));
        }
    }

    template <std::input_iterator I> constexpr List(I begin, I end) : List() {
        for (I current = begin; current != end; ++current) {
            this->emplace_back(*current);
        }
    }

    constexpr List(List &&other) noexcept
        : head{std::move(other.head)},
          back_{std::exchange(other.back_, nullptr)},
          alloc{std::move(other.alloc)} {}

    constexpr auto operator=(List &&other) noexcept -> List & {
        // Self comparison is handled by swap
        this->head.swap(other.head);
        std::swap(this->back_, other.back_);
        this->alloc = other.alloc;
        return *this;
    }

    constexpr List(const List &other, Alloc alloc)
        requires std::copy_constructible<T>
        : List(alloc) {
        std::unique_ptr<Node, typename Node::Deleter> *current = &this->head;

        for (const Node *src = other.head.get(); src != nullptr;
             src = src->next.get()) {
            *current = Node::make_node(this->alloc, nullptr, src->element);
            this->back_ = current->get();
            current = &(*current)->next;
        }
    }

    constexpr List(const List &other)
        requires std::copy_constructible<T>
        : List(other, Alloc{}) {}

    constexpr auto operator=(const List &other) -> List &
        requires std::copy_constructible<T>
    {
        List tmp(other);
        this->head.swap(tmp.head);
        this->back_ = tmp.back_;
        return *this;
    }

    constexpr ~List() {
        while (this->head) {
            std::unique_ptr next = std::move(this->head->next);
            this->head = std::move(next);
        }
    }

    [[nodiscard]] constexpr auto operator==(const List &other) const -> bool
        requires std::equality_comparable<T>
    {
        Node *current_ptr = this->head.get();
        Node *other_ptr = other.head.get();

        while (current_ptr != nullptr && other_ptr != nullptr) {
            if (current_ptr->element != other_ptr->element) {
                return false;
            }

            current_ptr = current_ptr->next.get();
            other_ptr = other_ptr->next.get();
        }

        return current_ptr == nullptr && other_ptr == nullptr;
    }

    ///
    /// Get the head element of the list
    ///
    constexpr auto car() -> std::optional<std::reference_wrapper<T>> {
        if (this->head == nullptr) {
            return std::nullopt;
        }
        return this->head->element;
    }

    ///
    /// Get the head element of the list
    ///
    [[nodiscard]] constexpr auto car() const
        -> std::optional<std::reference_wrapper<const T>> {
        if (this->head == nullptr) {
            return std::nullopt;
        }
        return this->head->element;
    }

    ///
    /// Get the tail elements of the list
    ///
    [[nodiscard]] constexpr auto cdr() -> std::ranges::view auto {
        auto iter = this->begin();
        if (iter == this->end()) {
            return std::ranges::subrange(this->begin(), this->end());
        }
        return std::ranges::subrange(std::next(this->begin()), this->end());
    }

    ///
    /// Get the tail elements of the list
    ///
    [[nodiscard]] constexpr auto cdr() const -> std::ranges::view auto {
        auto iter = this->begin();
        if (iter == this->end()) {
            return std::ranges::subrange(this->begin(), this->end());
        }
        return std::ranges::subrange(std::next(this->begin()), this->end());
    }

    ///
    /// O(n) index operation, this is the best you can get on a linked list
    ///
    template <class Self>
    [[nodiscard]] constexpr auto operator[](this Self &self, std::size_t idx)
        -> std::conditional_t<std::is_const_v<Self>, const T &, T &> {
        if (!std::in_range<std::ptrdiff_t>(idx)) {
            throw std::out_of_range(
                "Linked list index past the size of a ptrdiff");
        }
        const Iterator<T, std::is_const_v<Self>, Alloc> result =
            std::ranges::next(self.begin(), static_cast<std::ptrdiff_t>(idx),
                              self.end());
        if (result == self.end()) {
            throw std::out_of_range(
                std::format("Index out of bounds: {}", idx));
        }
        return *result;
    }

    ///
    /// Helper to get the Nth cdr of a list
    ///
    template <class Self>
    [[nodiscard]] constexpr auto cndr(this Self &self, std::size_t idx)
        -> std::ranges::view auto {
        if (!std::in_range<std::ptrdiff_t>(idx)) {
            throw std::out_of_range(
                "Linked list cndr past the size of a ptrdiff");
        }
        return self | std::views::drop(static_cast<std::ptrdiff_t>(idx));
    }

    ///
    /// Construct a value in place at the front
    ///
    template <class... Args>
    constexpr void emplace_front(Args &&...args)
        requires std::constructible_from<T, Args...>
    {
        this->head = Node::make_node(this->alloc, std::move(this->head),
                                     std::forward<Args>(args)...);

        if (this->head->next == nullptr) {
            this->back_ = this->head.get();
        }
    }

    ///
    /// Construct a value in place at the back
    ///
    template <class... Args>
    constexpr void emplace_back(Args &&...args)
        requires std::constructible_from<T, Args...>
    {
        if (this->head == nullptr) {
            this->head = Node::make_node(this->alloc, std::move(this->head),
                                         std::forward<Args>(args)...);
            this->back_ = this->head.get();
        } else {
            this->back_->next = Node::make_node(this->alloc, nullptr,
                                                std::forward<Args>(args)...);
            this->back_ = this->back_->next.get();
        }
    }

    ///
    /// Push a value onto the front of the list
    ///
    constexpr void push_front(T value) {
        this->head = Node::make_node(this->alloc, std::move(this->head),
                                     std::move(value));
        if (this->head->next == nullptr) {
            this->back_ = this->head.get();
        }
    }

    ///
    /// Push a value to the back of the list
    ///
    constexpr void push_back(T value) { this->emplace_back(std::move(value)); }

    ///
    /// Pop a value from the front of the list
    ///
    [[nodiscard]] constexpr auto pop_front() -> std::optional<T> {
        if (this->head == nullptr) {
            return std::nullopt;
        }

        T value = std::move(this->head->element);
        std::unique_ptr next{std::move(this->head->next)};
        this->head = std::move(next);
        if (this->head == nullptr) {
            this->back_ = nullptr;
        }

        return value;
    }

    ///
    /// Get the length of this list
    ///
    [[nodiscard]] constexpr auto length() const -> std::size_t {
        return std::ranges::distance(this->begin(), this->end());
    }

    ///
    /// Check if this list is empty
    ///
    [[nodiscard]] [[gnu::always_inline]] constexpr auto empty() const -> bool {
        return this->head == nullptr;
    }

    ///
    /// Reverse the list in place
    ///
    constexpr void reverse() {
        std::unique_ptr<Node, typename Node::Deleter> item =
            std::move(this->head);
        this->head = nullptr;
        while (item != nullptr) {
            std::unique_ptr old_head = std::move(this->head);
            std::unique_ptr next = std::move(item->next);
            this->head = std::move(item);
            this->head->next = std::move(old_head);
            item = std::move(next);

            if (this->head->next == nullptr) {
                this->back_ = this->head.get();
            }
        }
    }

    ///
    /// Start of a range of the elements in this list
    ///
    template <class Self>
    constexpr auto begin(this Self &self)
        -> Iterator<T, std::is_const_v<Self>, Alloc> {
        return Iterator<T, std::is_const_v<Self>, Alloc>(self.head.get());
    }

    ///
    /// End of a range of the elements in this list
    ///
    [[nodiscard]] constexpr auto end() const -> std::default_sentinel_t {
        return std::default_sentinel;
    }

    ///
    /// Get the front element of this list
    ///
    template <class Self>
    [[nodiscard]] constexpr auto front(this Self &self)
        -> cs2_lib::util::CopyConst<Self, T> & {
        if (self.head == nullptr) {
            throw std::out_of_range{
                "Tried to get the front element of an empty list."};
        }
        return self.head->element;
    }

    ///
    /// Get the back element of this list
    ///
    template <class Self>
    [[nodiscard]] constexpr auto back(this Self &self)
        -> cs2_lib::util::CopyConst<Self, T> & {
        if (self.head == nullptr) {
            throw std::out_of_range{
                "Tried to get the back element of an empty list."};
        }
        return self.back_->element;
    }

    [[nodiscard]] constexpr auto size() -> std::size_t {
        return std::ranges::distance(this);
    }

  private:
    std::unique_ptr<Node, typename Node::Deleter> head{nullptr};
    Node *back_{nullptr}; // invariant: nullptr iff head is nullptr, otherwise
                          // it is the last node
    Alloc alloc{};

    friend class Iterator<T, false, Alloc>;
    friend class Iterator<T, true, Alloc>;
};
static_assert(std::ranges::viewable_range<List<int>>);
static_assert(std::is_nothrow_move_constructible_v<List<int>>);
static_assert(std::is_nothrow_move_assignable_v<List<int>>);

template <std::ranges::input_range R>
List(std::from_range_t, R &&) -> List<std::ranges::range_value_t<R>>;

} // namespace cs2_lib::list

template <cs2_lib::util::Printable T, cs2_lib::util::Allocator Alloc>
struct std::formatter<cs2_lib::list::List<T, Alloc>>
    : public std::formatter<std::string> {
    template <class FormatCtx>
    auto format(const cs2_lib::list::List<T, Alloc> &list,
                FormatCtx &ctx) const {
        return std::formatter<std::string>::format(
            std::ranges::fold_left(
                list, "(List",
                [](std::string acc, const T &element) -> std::string {
                    if constexpr (std::formattable<T, char>) {
                        std::format_to(std::back_inserter(acc), " {}", element);
                    } else {
                        std::ostringstream oss{};
                        oss << element;
                        std::format_to(std::back_inserter(acc), " {}",
                                       oss.str());
                    }
                    return acc;
                }) +
                ")",
            ctx);
    }
};

namespace cs2_lib::list {
template <cs2_lib::util::Printable T, class Alloc = std::allocator<T>>
constexpr auto operator<<(std::ostream &stream,
                          const cs2_lib::list::List<T, Alloc> &list)
    -> std::ostream & {
    stream << std::format("{}", list);
    return stream;
}
} // namespace cs2_lib::list

template <class T, class Alloc>
const bool std::ranges::disable_sized_range<cs2_lib::list::List<T, Alloc>>{
    true};

#endif // HUTZDOG_CS2_LIB_LIST
