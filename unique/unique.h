#pragma once

#include "compressed_pair.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <typename T>
class DefaultDeleter {
public:
    DefaultDeleter() = default;

    template <typename U>
    DefaultDeleter(const DefaultDeleter<U>&) {
    }

    template <typename U>
    DefaultDeleter& operator=(const DefaultDeleter<U>&) {
        return *this;
    }

    DefaultDeleter(DefaultDeleter&&) noexcept = default;
    DefaultDeleter& operator=(DefaultDeleter&&) noexcept = default;

    void operator()(T* ptr) const {
        if (ptr != nullptr) {
            delete ptr;
        }
    }
};

template <typename T>
class DefaultDeleter<T[]> {
public:
    void operator()(T* ptr) const {
        if (ptr != nullptr) {
            delete[] ptr;
        }
    }
};

template <>
class DefaultDeleter<void> {
public:
    void operator()(void*) const {
    }
};

// Primary template
template <typename T, typename Deleter = DefaultDeleter<T>>
class UniquePtr {
private:
    CompressedPair<T*, Deleter> data_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors
    explicit UniquePtr(T* ptr = nullptr) {
        data_.GetFirst() = ptr;
    }

    template <typename PerfectDeleter>
    UniquePtr(T* ptr, PerfectDeleter&& deleter) {
        data_.GetFirst() = ptr;
        data_.GetSecond() = std::forward<PerfectDeleter>(deleter);
    }

    template <typename U, typename E>
    UniquePtr(UniquePtr<U, E>&& other) noexcept
        : data_(other.Release(), std::move(other.GetDeleter())) {
    }

    UniquePtr(const UniquePtr&) = delete;

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(const UniquePtr&) = delete;

    template <typename U, typename E>
    UniquePtr& operator=(UniquePtr<U, E>&& other) noexcept {
        Reset(other.Release());
        GetDeleter() = std::move(other.GetDeleter());
        other.GetDeleter() = E{};
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        data_.GetSecond()(data_.GetFirst());
        data_.GetFirst() = nullptr;
        data_.GetSecond() = Deleter{};
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* tmp = data_.GetFirst();
        data_.GetFirst() = nullptr;
        return tmp;
    }

    void Reset(T* ptr = nullptr) {
        T* old = data_.GetFirst();
        data_.GetFirst() = ptr;
        if (old != nullptr) {
            data_.GetSecond()(old);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(data_.GetFirst(), other.data_.GetFirst());
        std::swap(data_.GetSecond(), other.data_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() {
        return data_.GetFirst();
    }

    const T* Get() const {
        return data_.GetFirst();
    }

    Deleter& GetDeleter() {
        return data_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return data_.GetSecond();
    }
    explicit operator bool() const {
        return (data_.GetFirst() != nullptr);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    T& operator*() const {
        return *(data_.GetFirst());
    }
    T* operator->() const {
        return data_.GetFirst();
    }
};

// Specialization for arrays
template <typename T, typename Deleter>
class UniquePtr<T[], Deleter> {
private:
    CompressedPair<T*, Deleter> data_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    UniquePtr() = default;

    explicit UniquePtr(T* ptr = nullptr) : data_(ptr, Deleter{}) {
    }

    template <typename PerfectDeleter>
    UniquePtr(T* ptr, PerfectDeleter&& deleter)
        : data_(ptr, std::forward<PerfectDeleter>(deleter)) {
    }

    UniquePtr(UniquePtr&& other) noexcept : data_(other.Release(), std::move(other.GetDeleter())) {
    }

    UniquePtr(const UniquePtr&) = delete;

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        Reset(other.Release());
        GetDeleter() = std::move(other.GetDeleter());
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        Reset();
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* tmp = data_.GetFirst();
        data_.GetFirst() = nullptr;
        return tmp;
    }

    void Reset(T* ptr = nullptr) {
        T* old_ptr = data_.GetFirst();
        data_.GetFirst() = ptr;
        if (old_ptr != nullptr) {
            data_.GetSecond()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(data_.GetFirst(), other.data_.GetFirst());
        std::swap(data_.GetSecond(), other.data_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T& operator[](size_t ind) {
        return data_.GetFirst()[ind];
    }

    const T& operator[](size_t ind) const {
        return data_.GetFirst()[ind];
    }

    T* Get() {
        return data_.GetFirst();
    }

    const T* Get() const {
        return data_.GetFirst();
    }

    Deleter& GetDeleter() {
        return data_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return data_.GetSecond();
    }

    explicit operator bool() const {
        return (data_.GetFirst() != nullptr);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    T& operator*() const {
        return *(data_.GetFirst());
    }

    T* operator->() const {
        return data_.GetFirst();
    }
};

template <typename Deleter>
class UniquePtr<void, Deleter> {
private:
    CompressedPair<void*, Deleter> data_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors
    explicit UniquePtr(void* ptr = nullptr) {
        data_.GetFirst() = ptr;
    }

    template <typename PerfectDeleter>
    UniquePtr(void* ptr, PerfectDeleter&& deleter)
        : data_({ptr, std::forward<PerfectDeleter>(deleter)}) {
    }

    template <typename U, typename E>
    UniquePtr(UniquePtr<U, E>&& other) noexcept
        : data_(other.Release(), std::move(other.GetDeleter())) {
    }

    UniquePtr(const UniquePtr&) = delete;

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(const UniquePtr&) = delete;

    template <typename U, typename E>
    UniquePtr& operator=(UniquePtr<U, E>&& other) noexcept {
        data_ = CompressedPair<void*, Deleter>(other.Release(), std::move(other.GetDeleter()));
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        data_.GetSecond()(data_.GetFirst());
        data_.GetFirst() = nullptr;
        data_.GetSecond() = Deleter{};
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void* Release() {
        void* tmp = data_.GetFirst();
        data_.GetFirst() = nullptr;
        return tmp;
    }

    void Reset(void* ptr = nullptr) {
        void* old = data_.GetFirst();
        data_.GetFirst() = ptr;
        if (old != nullptr) {
            data_.GetSecond()(old);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(data_.GetFirst(), other.data_.GetFirst());
        std::swap(data_.GetSecond(), other.data_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    void* Get() {
        return data_.GetFirst();
    }

    const void* Get() const {
        return data_.GetFirst();
    }

    Deleter& GetDeleter() {
        return data_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return data_.GetSecond();
    }
    explicit operator bool() const {
        return (data_.GetFirst() != nullptr);
    }
};
