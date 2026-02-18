#pragma once

#include "common.h"

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#define RETURN_IF_ERR(r)                \
    do {                                \
        if (r.is_err()) {               \
            return Err(r.unwrap_err()); \
        }                               \
    } while (false)

#define RETURN_VOID_IF_ERR(r) \
    do {                      \
        if (r.is_err()) {     \
            return;           \
        }                     \
    } while (false)

namespace detail
{
struct ErrString;

template <typename T>
using VoidT = std::enable_if_t<std::is_same_v<T, void>, T>;

template <typename T>
using NonVoidT = std::enable_if_t<!std::is_same_v<T, void>, T>;

template <typename T>
using ErrStringT = std::enable_if_t<std::is_same_v<T, std::string>, ErrString>;

template <typename T>
struct Ok final {
    using value_type = T;

    explicit Ok(T const& t) noexcept
    : value(t)
    {
    }

    explicit Ok(T&& t) noexcept
    : value(std::move(t))
    {
    }

    value_type value;
};

template <>
struct Ok<void> final {
    using value_type = void;

    Ok() noexcept = default;
};

template <typename T>
struct Err final {
    using value_type = T;

    explicit Err(T const& t) noexcept
    : value(t)
    {
    }

    explicit Err(T&& t) noexcept
    : value(std::move(t))
    {
    }

    value_type value;
};

struct ErrString final {
    using value_type = std::string;

    explicit ErrString(std::string const& str) noexcept
    : value(str)
    {
    }

    explicit ErrString(std::string&& str) noexcept
    : value(std::move(str))
    {
    }

    Err<value_type> value;
};

template <typename T, typename E>
class [[nodiscard]] Result final {
private:
    static_assert(!std::is_same_v<E, void>, "Error type must not be void");

    using success_type = typename Ok<T>::value_type;
    using fail_type = typename Err<E>::value_type;
    using fallback_function = std::function<success_type(E const&)>;

public:
    Result(Ok<T> const& ok) noexcept
    : m_data(ok)
    {
    }

    Result(Ok<T>&& ok) noexcept
    : m_data(std::move(ok))
    {
    }

    Result(Err<E> const& err) noexcept
    : m_data(err)
    {
    }

    Result(Err<E>&& err) noexcept
    : m_data(std::move(err))
    {
    }

    template <typename V = E>
    Result(ErrStringT<V> const& err) noexcept
    : m_data(err.value)
    {
    }

    template <typename V = E>
    Result(ErrStringT<V>&& err) noexcept
    : m_data(std::move(err.value))
    {
    }

    [[nodiscard]] bool is_ok() const noexcept { return m_data.index() == kOkIndex; }

    [[nodiscard]] bool is_err() const noexcept { return m_data.index() == kErrIndex; }

    template <typename U = T>
    VoidT<U> expect(std::string const& message)
    {
        if (m_data.index() == kErrIndex) {
            throw std::runtime_error(message);
        }
    }

    template <typename U = T>
    [[nodiscard]] NonVoidT<U> expect(std::string const& message)
    {
        if (m_data.index() == kErrIndex) {
            throw std::runtime_error(message);
        }
        return move_value<Ok<T>>();
    }

    template <typename U = T>
    [[nodiscard]] NonVoidT<U> unwrap()
    {
        return expect("No value to unwrap");
    }

    template <typename U = T>
    [[nodiscard]] NonVoidT<U> unwrap_or(U const& alternative)
    {
        return is_ok() ? move_value<Ok<T>>() : alternative;
    }

    template <typename U = T>
    [[nodiscard]] NonVoidT<U> unwrap_or_else(fallback_function const& fn)
    {
        return is_ok() ? move_value<Ok<T>>() : fn(move_value<Err<E>>());
    }

    template <typename U = T>
    VoidT<U> unwrap_or_else(fallback_function const& fn)
    {
        if (is_err()) {
            fn(move_value<Err<E>>());
        }
    }

    [[nodiscard]] E unwrap_err()
    {
        if (m_data.index() == kOkIndex) {
            throw std::runtime_error("No error detected");
        }
        return move_value<Err<E>>();
    }

    ~Result() = default;

private:
    static constexpr size_t kEmptyIndex = 0;
    static constexpr size_t kOkIndex = 1;
    static constexpr size_t kErrIndex = 2;

    template <typename U>
    typename U::value_type move_value()
    {
        auto const item = std::move(std::get<U>(m_data).value);
        m_data = std::monostate{};
        return item;
    }

    std::variant<std::monostate, Ok<T>, Err<E>> m_data{};
};
} // namespace detail

template <typename T>
constexpr auto Ok(T&& t)
{
    return detail::Ok(std::forward<T>(t));
};

constexpr auto Ok() { return detail::Ok<void>(); };

template <typename T>
constexpr auto Err(T&& t)
{
    return detail::Err(std::forward<T>(t));
};

inline auto ErrString(std::string const& str) { return detail::ErrString(str); }

inline auto ErrString(std::string&& str) { return detail::ErrString(std::move(str)); }

inline auto ErrString(char const* str) { return detail::ErrString(str); }

template <typename T, typename E = std::string>
using Result = detail::Result<type_trait::DecayedNonReferenceT<T>, E>;
