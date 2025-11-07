#pragma once

#include <utility>
#include <type_traits>

template <class V>
constexpr bool kIsCompressed = std::is_empty_v<V> && !std::is_final_v<V>;

template <typename F, typename S, bool CompressedF = kIsCompressed<F>,
          bool CompressedS = kIsCompressed<S>, bool IsFBaseOfS = std::is_base_of_v<F, S>,
          bool IsSBaseOfF = std::is_base_of_v<S, F>>
class CompressedPair;

template <typename F, typename S>
class CompressedPair<F, S, true, true, true, false> : private F {
public:
    CompressedPair() : F(), second_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : F(std::forward<FF>(first)), second_(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return second_;
    }

    const S& GetSecond() const {
        return second_;
    }

private:
    S second_;
};

template <typename F, typename S>
class CompressedPair<F, S, true, true, false, false> : private F, private S {
public:
    CompressedPair() : F(), S() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : F(std::forward<FF>(first)), S(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return *this;
    }

    const S& GetSecond() const {
        return *this;
    }
};

template <typename F, typename S>
class CompressedPair<F, S, true, true, false, true> : private S {
public:
    CompressedPair() : F(), S() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : F(std::forward<FF>(first)), S(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return *this;
    }

    const S& GetSecond() const {
        return *this;
    }
};

template <typename F, typename S, bool BoolF, bool BoolS>
class CompressedPair<F, S, true, false, BoolF, BoolS> : private F {
public:
    CompressedPair() : F(), second_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : F(std::forward<FF>(first)), second_(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return second_;
    }

    const S& GetSecond() const {
        return second_;
    }

private:
    S second_;
};

template <typename F, typename S, bool BoolF, bool BoolS>
class CompressedPair<F, S, false, true, BoolF, BoolS> : private S {
public:
    CompressedPair() : S(), first_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : S(std::forward<SS>(second)), first_(std::forward<FF>(first)) {
    }

    F& GetFirst() {
        return first_;
    }

    const F& GetFirst() const {
        return first_;
    }

    S& GetSecond() {
        return *this;
    }

    const S& GetSecond() const {
        return *this;
    }

private:
    F first_;
};

template <typename F, typename S, bool BoolF, bool BoolS>
class CompressedPair<F, S, false, false, BoolF, BoolS> {
public:
    CompressedPair() : first_(), second_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : first_(std::forward<FF>(first)), second_(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return first_;
    }

    const F& GetFirst() const {
        return first_;
    }

    S& GetSecond() {
        return second_;
    }

    const S& GetSecond() const {
        return second_;
    }

private:
    F first_;
    S second_;
};

template <typename F>
class CompressedPair<F, F, false, false, true, true> : private F {
public:
    CompressedPair() : first_(), second_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : first_(std::forward<FF>(first)), second_(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return first_;
    }

    const F& GetFirst() const {
        return first_;
    }

    F& GetSecond() {
        return second_;
    }

    const F& GetSecond() const {
        return second_;
    }

private:
    F first_;
    F second_;
};

template <typename F>
class CompressedPair<F, F, true, true, true, true> : private F {
public:
    CompressedPair() : F(), second_() {
    }

    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : F(std::forward<FF>(first)), second_(std::forward<SS>(second)) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    F& GetSecond() {
        return second_;
    }

    const F& GetSecond() const {
        return second_;
    }

private:
    F second_;
};
