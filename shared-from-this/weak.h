#pragma once

#include <cstddef>
#include "sw_fwd.h"  // Forward declaration
#include "shared.h"

// https://en.cppreference.com/w/cpp/memory/weak_ptr
template <typename T>
class WeakPtr {
public:
    template <typename U>
    friend class SharedPtr;
    template <typename U>
    friend class WeakPtr;
    template <typename U>
    friend class EnableSharedFromThis;
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    WeakPtr() = default;

    WeakPtr(std::nullptr_t) : block_(nullptr), ptr_(nullptr) {
    }

    WeakPtr(const WeakPtr& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_) {
            ++(block_->weak());
        }
    }

    WeakPtr(WeakPtr&& other) noexcept : block_(other.block_), ptr_(other.ptr_) {
        other.block_ = nullptr;
        other.ptr_ = nullptr;
    }

    template <typename U>
    WeakPtr(const WeakPtr<U>& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_) {
            ++(block_->weak());
        }
    }

    template <typename U>
    WeakPtr(WeakPtr<U>&& other) noexcept : block_(other.block_), ptr_(other.ptr_) {
        other.block_ = nullptr;
        other.ptr_ = nullptr;
    }

    // Demote `SharedPtr`
    // #2 from https://en.cppreference.com/w/cpp/memory/weak_ptr/weak_ptr

    WeakPtr(const SharedPtr<T>& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_ && !Expired()) {
            ++(block_->weak());
        }
    }

    template <typename U>
    WeakPtr(const SharedPtr<U>& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_) {
            ++(block_->weak());
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    WeakPtr& operator=(const WeakPtr& other) {
        if (this != &other) {
            Reset();
            block_ = other.block_;
            ptr_ = other.ptr_;
            if (block_) {
                ++(block_->weak());
            }
        }
        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {
        if (this != &other) {
            Reset();
            block_ = other.block_;
            ptr_ = other.ptr_;
            other.block_ = nullptr;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~WeakPtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() {
        if (block_) {
            --(block_->weak());
            if (block_->weak() == 0 && block_->strong() == 0) {
                delete block_;
            }
            block_ = nullptr;
        }
        ptr_ = nullptr;
    }

    void Swap(WeakPtr& other) {
        std::swap(block_, other.block_);
        std::swap(ptr_, other.ptr_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    size_t UseCount() const {
        if (block_) {
            return block_->strong();
        }
        return 0;
    }

    bool Expired() const {
        if (!block_) {
            return true;
        }
        return (block_->strong() == 0);
    }

    SharedPtr<T> Lock() const {
        if (Expired()) {
            SharedPtr<T> tmp = SharedPtr<T>();
            return tmp;
        }
        SharedPtr<T> tmp = SharedPtr<T>(*this);
        return tmp;
    }

private:
    ControlBlockBase* block_ = nullptr;
    T* ptr_ = nullptr;
};
