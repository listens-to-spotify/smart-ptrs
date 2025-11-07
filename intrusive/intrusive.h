#pragma once

#include <cstddef>  // for std::nullptr_t
#include <type_traits>
#include <utility>  // for std::exchange / std::swap

class SimpleCounter {
public:
    size_t IncRef() {
        return ++count_;
    }

    size_t DecRef() {
        if (count_ > 0) {
            return --count_;
        }
        return 0;
    }

    size_t RefCount() const {
        return count_;
    }

private:
    size_t count_ = 0;
};

struct DefaultDelete {
    template <typename T>
    static void Destroy(T* object) {
        delete object;
    }
};

template <typename Derived, typename Counter /*<Derived>*/, typename Deleter /*<Derived>*/>
class RefCounted {
public:
    RefCounted() = default;

    RefCounted(const RefCounted&) {
    }

    RefCounted& operator=(const RefCounted&) {
        return *this;
    }

    // Increase reference counter.
    void IncRef() {
        counter_.IncRef();
    }

    // Decrease reference counter.
    // Destroy object using Deleter when the last instance dies.

    void DecRef() {
        counter_.DecRef();
        if (counter_.RefCount() == 0) {
            Deleter::Destroy(static_cast<const Derived*>(this));
        }
    }

    template <typename DerivedTrash>
    void DecRef() {
        counter_.DecRef();
        if (counter_.RefCount() == 0) {
            Deleter::Destroy(static_cast<const DerivedTrash*>(this));
        }
    }

    // Get current counter value (the number of strong references).
    size_t RefCount() const {
        return counter_.RefCount();
    }

private:
    Counter counter_;
};

template <typename Derived, typename D = DefaultDelete>
using SimpleRefCounted = RefCounted<Derived, SimpleCounter, D>;

template <typename T>
class IntrusivePtr {
    template <typename Y>
    friend class IntrusivePtr;

    T* ptr_ = nullptr;

public:
    // Constructors

    IntrusivePtr() = default;

    IntrusivePtr(std::nullptr_t) : ptr_(nullptr) {
    }

    IntrusivePtr(T* ptr) {
        if (ptr) {
            ptr->IncRef();
            ptr_ = ptr;
        }
    }

    template <typename U>
    IntrusivePtr(U* ptr) {
        if (ptr) {
            ptr->IncRef();
            ptr_ = ptr;
        }
    }

    template <typename Y>
    IntrusivePtr(const IntrusivePtr<Y>& other) {
        if (other.ptr_) {
            other.ptr_->IncRef();
            ptr_ = other.ptr_;
        }
    }

    template <typename Y>
    IntrusivePtr(IntrusivePtr<Y>&& other) : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    IntrusivePtr(const IntrusivePtr& other) {
        if (other.ptr_) {
            other.ptr_->IncRef();
            ptr_ = other.ptr_;
        }
    }

    IntrusivePtr(IntrusivePtr&& other) : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    // `operator=`-s
    IntrusivePtr& operator=(const IntrusivePtr& other) {
        if (this != &other) {
            Reset();
            if (other.ptr_) {
                other.ptr_->IncRef();
                ptr_ = other.ptr_;
            }
        }
        return *this;
    }

    template <typename U>
    IntrusivePtr& operator=(const IntrusivePtr<U>& other) {
        if (static_cast<const void*>(this) != static_cast<const void*>(&other)) {
            Reset();
            if (other.ptr_) {
                other.ptr_->IncRef();
                ptr_ = other.ptr_;
            }
        }
        return *this;
    }

    IntrusivePtr& operator=(IntrusivePtr&& other) noexcept {
        if (this != &other) {
            Reset();
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    template <typename U>
    IntrusivePtr& operator=(IntrusivePtr<U>&& other) noexcept {
        if (static_cast<const void*>(this) != static_cast<const void*>(&other)) {
            Reset();
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Destructor
    ~IntrusivePtr() {
        Reset();
    }

    // Modifiers
    void Reset() {
        if (ptr_) {
            ptr_->DecRef();
            ptr_ = nullptr;
        }
    }

    void Reset(T* ptr) {
        if (ptr != ptr_) {
            Reset();
            ptr_ = ptr;
            if (ptr_) {
                ptr_->IncRef();
            }
        }
    }

    template <typename U>
    void Reset(U* ptr) {
        if (ptr != ptr_) {
            Reset();
            ptr_ = ptr;
            if (ptr_) {
                ptr_->IncRef();
            }
        }
    }

    void Swap(IntrusivePtr& other) {
        std::swap(ptr_, other.ptr_);
    }

    // Observers
    T* Get() const {
        return ptr_;
    }

    T& operator*() const {
        return *ptr_;
    }

    T* operator->() const {
        return ptr_;
    }

    size_t UseCount() const {
        if (ptr_) {
            return ptr_->RefCount();
        }
        return 0;
    }

    explicit operator bool() const {
        return (ptr_ != nullptr);
    }
};

template <typename T, typename... Args>
IntrusivePtr<T> MakeIntrusive(Args&&... args) {
    return IntrusivePtr<T>(new T(std::forward<Args>(args)...));
}
