#pragma once

#include "common.h"

#include <mutex>
#include <optional>

namespace detail
{
template <typename ValueT, typename MutexT, template <typename T> typename LockT>
class Mutex;

template <typename ValueT, typename MutexT, template <typename T> typename LockT>
class [[nodiscard]] MutexGuard final {
public:
    using value_type = ValueT;
    using mutex_type = MutexT;
    using lock_type = LockT<mutex_type>;

    MutexGuard(MutexGuard&&) = default;
    MutexGuard& operator=(MutexGuard&&) = default;

    MutexGuard(MutexGuard const&) = delete;
    MutexGuard& operator=(MutexGuard const&) = delete;

    ~MutexGuard() = default;

    value_type& get() & { return m_value; }

    value_type& operator*() & { return m_value; }

    value_type* operator->() & { return &m_value; }

    value_type const& get() const& { return m_value; }

    value_type const& operator*() const& { return m_value; }

    value_type const* operator->() const& { return &m_value; }

    value_type& get() && = delete;

    value_type& operator*() && = delete;

    value_type* operator->() && = delete;

private:
    friend class Mutex<value_type, mutex_type, LockT>;

    MutexGuard(value_type& value, mutex_type& mutex)
    : m_value(value)
    , m_lock(mutex)
    {
    }

    MutexGuard(value_type& value, mutex_type& mutex, std::adopt_lock_t adopt)
    : m_value(value)
    , m_lock(mutex, adopt)
    {
    }

    value_type& m_value;
    lock_type m_lock;
};

template <typename ValueT, typename MutexT = std::mutex, template <typename T> typename LockT = std::unique_lock>
class Mutex final {
public:
    using value_type = ValueT;
    using mutex_type = MutexT;
    using lock_type = LockT<mutex_type>;
    using guard_type = MutexGuard<value_type, mutex_type, LockT>;

    Mutex(Mutex&&) = default;
    Mutex& operator=(Mutex&&) = default;

    Mutex(Mutex const&) = delete;
    Mutex& operator=(Mutex const&) = delete;

    ~Mutex() = default;

    template <typename... Args>
    Mutex(Args&&... args)
    : m_value(std::forward<Args>(args)...)
    {
    }

    [[nodiscard]] guard_type lock() { return guard_type(m_value, m_mutex); }

    [[nodiscard]] std::optional<guard_type> try_lock()
    {
        return (m_mutex.try_lock()) ? std::optional(guard_type(m_value, m_mutex, std::adopt_lock)) : std::nullopt;
    }

private:
    value_type m_value;
    mutex_type m_mutex{};
};
} // namespace detail

template <typename ValueT, typename MutexT, template <typename T> typename LockT>
using MutexGuard = detail::MutexGuard<ValueT, MutexT, LockT>;

template <typename T>
using Mutex = detail::Mutex<type_trait::DecayedNonReferenceT<T>>;
