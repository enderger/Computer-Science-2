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
#ifndef CS2LIB_ADAPTOR
#define CS2LIB_ADAPTOR

#include <concepts>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

#include <cs2lib/util.hpp>

namespace cs2_lib::adaptor {
///
/// A sequence indexed through the front. This allows my structures to be front
/// indexed (e.g. singly linked stacks)
///
template <class C>
concept FrontSequence =
    requires(C coll, const C const_coll, typename C::value_type value) {
        coll.push_front(std::move(value));
        coll.pop_front();
        { coll.front() } -> std::same_as<typename C::value_type &>;
        { const_coll.front() } -> std::same_as<const typename C::value_type &>;
        { const_coll.empty() } -> std::convertible_to<bool>;
    };

///
/// Extension of a front sequence that has an emplace operation
/// This is extra, so we don't have a generic EmplacableSequence
///
template <class C>
concept EmplacableFrontSequence =
    requires(C coll, typename C::value_type value) {
        coll.emplace_front(std::move(value));
    } && FrontSequence<C>;

///
/// A sequence indexed through the back. This allows using std::stack structures
///
template <class C>
concept BackSequence =
    requires(C coll, const C const_coll, typename C::value_type value) {
        coll.push_back(std::move(value));
        coll.pop_back();
        { coll.back() } -> std::same_as<typename C::value_type &>;
        { const_coll.back() } -> std::same_as<const typename C::value_type &>;
        { const_coll.empty() } -> std::convertible_to<bool>;
    };

///
/// Extension of a back sequence that has an emplace operation
/// This is extra, so we don't have a generic EmplacableSequence
///
template <class C>
concept EmplacableBackSequence =
    requires(C coll, typename C::value_type value) {
        coll.emplace_back(std::move(value));
    } && BackSequence<C>;

///
/// A stack-usable sequence, which can either push/pop from the front or the
/// back
///
template <class C>
concept StackSequence = FrontSequence<C> || BackSequence<C>;

///
/// A generic stack facade, supporting both front and back sequences
///
template <StackSequence S> class Stack {
  public:
    using value_type = typename S::value_type;

    constexpr Stack()
        requires std::default_initializable<S>
    = default;

    constexpr auto push(Stack::value_type value)
        requires FrontSequence<S>
    {
        return this->sequence.push_front(std::move(value));
    }

    constexpr auto push(Stack::value_type value)
        requires(!FrontSequence<S>) && BackSequence<S>
    {
        return this->sequence.push_back(std::move(value));
    }

    template <class... Args>
    constexpr auto emplace(Args &&...args) -> Stack::value_type &
        requires(FrontSequence<S> && EmplacableFrontSequence<S>) ||
                (!FrontSequence<S> && EmplacableBackSequence<S>)
    {
        if constexpr (FrontSequence<S>) {
            (void)this->sequence.emplace_front(std::forward<Args>(args)...);
        } else if constexpr (BackSequence<S>) {
            (void)this->sequence.emplace_back(std::forward<Args>(args)...);
        } else {
            static_assert(false, "Tried to emplace unsupported sequence type");
        }
        return this->peek()->get();
    }

    constexpr auto pop() -> std::optional<Stack::value_type> {
        if (this->empty()) {
            return std::nullopt;
        }

        Stack::value_type top = std::move(this->peek()->get());

        if constexpr (FrontSequence<S>) {
            (void)this->sequence.pop_front();
        } else if constexpr (BackSequence<S>) {
            (void)this->sequence.pop_back();
        } else {
            static_assert(false, "Sequence type not supported");
        }

        return top;
    }

    template <class Self>
    [[nodiscard]] constexpr auto peek(this Self &self)
        -> std::optional<std::reference_wrapper<
            cs2_lib::util::CopyConst<Self, Stack::value_type>>>
        requires FrontSequence<S>
    {
        if (self.empty()) {
            return std::nullopt;
        }
        return self.sequence.front();
    }

    template <class Self>
    [[nodiscard]] constexpr auto peek(this Self &self)
        -> std::optional<std::reference_wrapper<
            cs2_lib::util::CopyConst<Self, Stack::value_type>>>
        requires(!FrontSequence<S>) && BackSequence<S>
    {
        if (self.empty()) {
            return std::nullopt;
        }
        return self.sequence.back();
    }

    [[nodiscard]] constexpr auto empty() const {
        return this->sequence.empty();
    }

    static constexpr const bool uses_front = FrontSequence<S>;
    static constexpr const bool uses_back =
        !Stack::uses_front && BackSequence<S>;

  private:
    S sequence;
};
} // namespace cs2_lib::adaptor

#endif // CS2LIB_ADAPTOR
