#pragma once

#include "sw_fwd.h"  // Forward declaration
#include <cstddef>   // std::nullptr_t
#include <type_traits>
#include <utility>

template <typename T>
class EnableSharedFromThis;

class ControlBlockBase {
public:
    int& strong() {  // NOLINT
        return strong_;
    }

    int& weak() {  // NOLINT
        return weak_;
    }

    int strong() const {  // NOLINT
        return strong_;
    }

    int weak() const {  // NOLINT
        return weak_;
    }

    virtual ~ControlBlockBase() = default;
    virtual void* get() = 0;              // NOLINT
    virtual const void* get() const = 0;  // NOLINT
    virtual void DestroyObj() = 0;

private:
    int strong_ = 0;
    int weak_ = 0;
};

template <typename T>
class ControlBlock : public ControlBlockBase {
public:
    template <typename... Args>
    ControlBlock(Args&&... args) {
        new (&storage_) T(std::forward<Args>(args)...);
        obj_instance_ = true;
    }

    explicit ControlBlock(T* ptr) : external_ptr_(ptr), obj_instance_(false) {
    }

    T* GetPtr() {
        if (obj_instance_) {
            return reinterpret_cast<T*>(&storage_);
        } else {
            return external_ptr_;
        }
    }

    const T* GetPtr() const {
        if (obj_instance_) {
            return reinterpret_cast<const T*>(&storage_);
        } else {
            return external_ptr_;
        }
    }

    void* get() override {
        return GetPtr();
    }

    const void* get() const override {
        return GetPtr();
    }

    void DestroyObj() override {
        if (obj_instance_) {
            reinterpret_cast<T*>(&storage_)->~T();
        } else {
            delete GetPtr();
        }
    }

private:
    std::aligned_storage_t<sizeof(T), alignof(T)> storage_;
    T* external_ptr_ = nullptr;
    bool obj_instance_ = false;
};

class ESFTBase {
public:
    virtual void InitWeak(ControlBlockBase* block, void* ptr) noexcept = 0;
    virtual ~ESFTBase() = default;
};

template <typename T>
class SharedPtr {
private:
    ControlBlockBase* block_ = nullptr;
    T* ptr_ = nullptr;

    void InitESFT() {
        if (ptr_) {
            if constexpr (std::is_convertible_v<T*, ESFTBase*>) {
                if (block_ && block_->strong() > 0) {
                    static_cast<ESFTBase*>(ptr_)->InitWeak(block_, ptr_);
                }
            }
        }
    }

public:
    template <typename U>
    friend class SharedPtr;
    template <typename U>
    friend class WeakPtr;

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    SharedPtr() = default;

    SharedPtr(std::nullptr_t) : block_(nullptr), ptr_(nullptr) {
    }

    explicit SharedPtr(T* ptr) : block_(new ControlBlock<T>(ptr)), ptr_(ptr) {
        if (block_) {
            block_->strong() = 1;
            InitESFT();
        }
    }

    template <typename U>
    explicit SharedPtr(U* ptr) : block_(new ControlBlock<U>(ptr)), ptr_(ptr) {
        if (block_) {
            block_->strong() = 1;
            InitESFT();
        }
    }

    SharedPtr(const SharedPtr& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_) {
            ++(block_->strong());
            InitESFT();
        }
    }

    template <typename U>
    SharedPtr(const SharedPtr<U>& other) : block_(other.block_), ptr_(other.ptr_) {
        if (block_) {
            ++(block_->strong());
            InitESFT();
        }
    }

    SharedPtr(SharedPtr&& other) noexcept : block_(other.block_), ptr_(other.ptr_) {
        other.block_ = nullptr;
        other.ptr_ = nullptr;
    }

    template <typename U>
    SharedPtr(SharedPtr<U>&& other) noexcept : block_(other.block_), ptr_(other.ptr_) {
        other.block_ = nullptr;
        other.ptr_ = nullptr;
    }

    // Aliasing constructor
    // #8 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    template <typename Y>
    SharedPtr(const SharedPtr<Y>& other, T* ptr) : block_(other.block_), ptr_(ptr) {
        if (block_) {
            ++(block_->strong());
        }
        InitESFT();
    }

    SharedPtr& operator=(const SharedPtr& other) {
        if (this != &other) {
            Reset();
            block_ = other.block_;
            ptr_ = other.ptr_;
            if (block_) {
                ++(block_->strong());
                InitESFT();
            }
        }
        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this != &other) {
            Reset();
            block_ = other.block_;
            ptr_ = other.ptr_;
            other.block_ = nullptr;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    ~SharedPtr() {
        Reset();
    }

    void Reset() {
        if (block_) {
            --(block_->strong());
            if (block_->strong() == 0) {

                // Magic
                ++(block_->weak());
                block_->DestroyObj();  // When we do ~T (what means ~EnableSharedFromThis<T>)
                                       // that causes ~WeakPtr<T> (what means Reset())
                /* void Reset() {
                    if (block_) {
                        --(block_->weak());
                        if (block_->weak() == 0 && block_->strong() == 0) {
                            delete block_; <-- since there we delete block if weak == 0
                        }                       we should't do that because then
                        block_ = nullptr;
                    }
                    ptr_ = nullptr;
                    }
                */

                --(block_->weak());  // so we inc and then dec

                if (block_->weak() == 0) {
                    delete block_;  // <-- here we delete block_ again. DOUBLE FREE
                }
            }
            block_ = nullptr;
        }
        ptr_ = nullptr;
    }

    void Reset(T* ptr) {
        if (ptr != ptr_) {
            Reset();
            if (ptr) {
                block_ = new ControlBlock<T>(ptr);
                ptr_ = ptr;
                block_->strong() = 1;
                InitESFT();
            }
        }
    }

    template <typename U>
    void Reset(U* ptr) {
        if (ptr != ptr_) {
            Reset();
            if (ptr) {
                block_ = new ControlBlock<U>(ptr);
                ptr_ = ptr;
                block_->strong() = 1;
                InitESFT();
            }
        }
    }

    void Swap(SharedPtr& other) {
        std::swap(block_, other.block_);
        std::swap(ptr_, other.ptr_);
    }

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
        if (block_) {
            return block_->strong();
        }
        return 0;
    }

    explicit operator bool() const {
        return (ptr_ != nullptr);
    }

    // Promote `WeakPtr`
    // #11 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    explicit SharedPtr(const WeakPtr<T>& other) {
        if (!other.Expired()) {
            ptr_ = other.ptr_;
            block_ = other.block_;
            if (block_) {
                ++(block_->strong());
            }
        } else {
            throw BadWeakPtr{};
        }
    }

    template <typename U>
    explicit SharedPtr(const WeakPtr<U>& other) {
        if (!other.Expired()) {
            ptr_ = other.ptr_;
            block_ = other.block_;
            if (block_) {
                ++(block_->strong());
            }
        } else {
            throw BadWeakPtr{};
        }
    }

    bool operator==(const SharedPtr& other) const {
        return (ptr_ == other.ptr_);
    }

    template <typename U>
    bool operator==(const SharedPtr<U>& other) const {
        return (ptr_ == other.ptr_);
    }

    template <typename U, typename... Args>
    friend SharedPtr<U> MakeShared(Args&&... args);
};

template <typename U, typename... Args>
SharedPtr<U> MakeShared(Args&&... args) {
    auto* block = new ControlBlock<U>(std::forward<Args>(args)...);
    SharedPtr<U> result;
    result.block_ = block;
    result.ptr_ = static_cast<U*>(block->GetPtr());
    result.block_->strong() = 1;

    if constexpr (std::is_convertible_v<U*, ESFTBase*>) {
        static_cast<ESFTBase*>(result.ptr_)->InitWeak(result.block_, result.ptr_);
    }

    return result;
}

template <typename T>
class EnableSharedFromThis : public ESFTBase {
private:
    WeakPtr<T> weak_this_ = nullptr;

public:
    void InitWeakThis(const SharedPtr<T>& other) {
        if (weak_this_.Expired()) {
            weak_this_ = other;
        }
    }

    void InitWeak(ControlBlockBase* block, void* ptr) noexcept override {
        if (weak_this_.Expired()) {
            weak_this_.block_ = block;
            weak_this_.ptr_ = static_cast<T*>(ptr);
            if (block) {
                ++(block->weak());
            }
        }
    }

    SharedPtr<T> SharedFromThis() {
        return weak_this_.Lock();
    }

    SharedPtr<const T> SharedFromThis() const {
        return weak_this_.Lock();
    }

    WeakPtr<T> WeakFromThis() noexcept {
        return weak_this_;
    }

    WeakPtr<const T> WeakFromThis() const noexcept {
        return weak_this_;
    }
};
