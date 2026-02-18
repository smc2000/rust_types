#pragma once

#include "common.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace detail
{
template <typename T>
struct raw_pointer_type {
    using type = typename T::element_type*;
};

template <typename T>
struct raw_pointer_type<T*> {
    using type = T*;
};

template <typename T>
using raw_pointer_type_t = typename raw_pointer_type<T>::type;

template <typename T>
using SmartPtrT = std::enable_if_t<!std::is_pointer_v<T>, T>;

struct None final {};

template <typename T>
struct Some final {
public:
    static_assert(!std::is_same_v<T, std::nullptr_t>);

    using value_type = T;

    explicit constexpr Some(value_type const& v)
    : value(v)
    {
    }

    explicit constexpr Some(value_type&& v) noexcept
    : value(std::move(v))
    {
    }

    value_type value;
};

template <typename T>
class OptionalPointer {
public:
    using value_type = T;
    using raw_pointer_type = raw_pointer_type_t<T>;

    OptionalPointer(OptionalPointer const&) = default;
    OptionalPointer(OptionalPointer&&) noexcept = default;

    explicit constexpr OptionalPointer(std::nullptr_t) noexcept
    : m_value(nullptr)
    {
    }

    constexpr OptionalPointer(None) noexcept
    : m_value(nullptr)
    {
    }

    constexpr OptionalPointer(Some<raw_pointer_type> some)
    : m_value(some.value)
    {
    }

    template <typename U = value_type>
    constexpr OptionalPointer(Some<SmartPtrT<U>> const& some)
    : m_value(some.value)
    {
    }

    template <typename U = value_type>
    constexpr OptionalPointer(Some<SmartPtrT<U>>&& some) noexcept
    : m_value(std::move(some.value))
    {
    }

    OptionalPointer& operator=(OptionalPointer const&) = default;
    OptionalPointer& operator=(OptionalPointer&&) noexcept = default;

    OptionalPointer& operator=(None) noexcept
    {
        m_value = nullptr;
        return *this;
    }

    OptionalPointer& operator=(Some<value_type> const& some)
    {
        m_value = some.value;
        return *this;
    }

    OptionalPointer& operator=(Some<value_type>&& some) noexcept
    {
        m_value = std::move(some.value);
        return *this;
    }

    [[nodiscard]] bool is_some() const noexcept { return m_value != nullptr; }

    [[nodiscard]] bool is_none() const noexcept { return m_value == nullptr; }

    [[nodiscard]] value_type unwrap()
    {
        if (is_none()) {
            throw std::runtime_error("No value to unwrap");
        }
        return move_value();
    }

    [[nodiscard]] value_type unwrap_or(value_type alternative) noexcept { return (is_some()) ? move_value() : alternative; }

    [[nodiscard]] value_type unwrap_or_else(std::function<value_type()> const& fn) noexcept
    {
        return (is_some()) ? move_value() : fn();
    }

protected:
    ~OptionalPointer() = default;

private:
    value_type move_value() { return std::exchange(m_value, nullptr); }

    value_type m_value;
};

template <typename T>
class [[nodiscard]] Option final {
public:
    using value_type = T;

    Option(Option const& option)
    : m_hasValue(option.m_hasValue)
    {
        if (is_some()) {
            new (&value) value_type(option.value);
        }
    }

    Option(Option&& option) noexcept
    : m_hasValue(std::exchange(option.m_hasValue, false))
    {
        if (is_some()) {
            new (&value) value_type(std::move(option.value));
        }
    }

    constexpr Option(None) noexcept {}

    constexpr Option(Some<value_type> const& some)
    : m_hasValue(true)
    , value(some.value)
    {
    }

    constexpr Option(Some<value_type>&& some) noexcept
    : m_hasValue(true)
    , value(std::move(some.value))
    {
    }

    Option& operator=(Option const& option)
    {
        if (is_some() && option.is_some()) {
            value = option.value;
        }
        else if (option.is_some()) {
            new (&value) value_type(option.value);
        }
        else if (is_some()) {
            value.~value_type();
        }
        m_hasValue = option.m_hasValue;
        return *this;
    }

    Option& operator=(Option&& option) noexcept
    {
        if (is_some() && option.is_some()) {
            value = std::move(option.value);
        }
        else if (option.is_some()) {
            new (&value) value_type(std::move(option.value));
        }
        else if (is_some()) {
            value.~value_type();
        }
        m_hasValue = option.m_hasValue;
        return *this;
    }

    Option& operator=(None) noexcept
    {
        this->~Option();
        m_hasValue = false;
        return *this;
    }

    Option& operator=(Some<value_type> const& some)
    {
        if (is_some()) {
            value = some.value;
        }
        else {
            new (&value) value_type(some.value);
        }
        m_hasValue = true;
        return *this;
    }

    Option& operator=(Some<value_type>&& some) noexcept
    {
        if (is_some()) {
            value = std::move(some.value);
        }
        else {
            new (&value) value_type(std::move(some.value));
        }
        m_hasValue = true;
        return *this;
    }

    ~Option() noexcept
    {
        if (is_some()) {
            value.~value_type();
        }
    }

    [[nodiscard]] bool is_some() const noexcept { return m_hasValue; }

    [[nodiscard]] bool is_none() const noexcept { return !m_hasValue; }

    [[nodiscard]] value_type unwrap()
    {
        if (is_none()) {
            throw std::runtime_error("No value to unwrap");
        }
        return move_value();
    }

    [[nodiscard]] value_type unwrap_or(value_type const& alternative) noexcept
    {
        return (is_some()) ? move_value() : alternative;
    }

    [[nodiscard]] value_type unwrap_or_else(std::function<value_type()> const& fn) noexcept
    {
        return (is_some()) ? move_value() : fn();
    }

private:
    value_type move_value()
    {
        m_hasValue = false;
        return value;
    }

    bool m_hasValue = false;

    union {
        None empty{};
        value_type value;
    };
};

template <>
class [[nodiscard]] Option<bool> final {
public:
    using value_type = bool;

    Option(Option const&) noexcept = default;
    Option(Option&&) noexcept = default;

    constexpr Option(None) noexcept {}

    constexpr Option(Some<value_type> some) noexcept
    : m_value(kExistBit | some.value)
    {
    }

    Option& operator=(Option const&) noexcept = default;
    Option& operator=(Option&&) noexcept = default;

    [[nodiscard]] bool is_some() const noexcept { return m_value & kExistBit; }

    [[nodiscard]] bool is_none() const noexcept { return !(m_value & kExistBit); }

    [[nodiscard]] value_type unwrap()
    {
        if (is_none()) {
            throw std::runtime_error("No value to unwrap");
        }
        return move_value();
    }

    [[nodiscard]] value_type unwrap_or(value_type alternative) noexcept { return (is_some()) ? move_value() : alternative; }

    [[nodiscard]] value_type unwrap_or_else(std::function<value_type()> const& fn) noexcept
    {
        return (is_some()) ? move_value() : fn();
    }

private:
    static constexpr uint8_t kValueBit = 0x01;
    static constexpr uint8_t kExistBit = 0x02;

    value_type move_value() noexcept
    {
        m_value &= kValueBit;
        return m_value;
    }

    uint8_t m_value = 0;
};

#define MAKE_OPTION_PTR(type)                                               \
    template <typename T>                                                   \
    class [[nodiscard]] Option<type> final : public OptionalPointer<type> { \
    public:                                                                 \
        using value_type = T;                                               \
        using raw_pointer_type = raw_pointer_type_t<type>;                  \
                                                                            \
        Option(Option const&) = default;                                    \
        Option(Option&&) noexcept = default;                                \
                                                                            \
        constexpr Option(std::nullptr_t) noexcept                           \
        : OptionalPointer<type>(nullptr)                                    \
        {                                                                   \
        }                                                                   \
                                                                            \
        constexpr Option(None none) noexcept                                \
        : OptionalPointer<type>(none)                                       \
        {                                                                   \
        }                                                                   \
                                                                            \
        constexpr Option(Some<raw_pointer_type> some)                       \
        : OptionalPointer<type>(some)                                       \
        {                                                                   \
        }                                                                   \
                                                                            \
        template <typename U = type>                                        \
        constexpr Option(Some<SmartPtrT<U>> const& some)                    \
        : OptionalPointer<type>(some)                                       \
        {                                                                   \
        }                                                                   \
                                                                            \
        template <typename U = type>                                        \
        constexpr Option(Some<SmartPtrT<U>>&& some) noexcept                \
        : OptionalPointer<type>(std::move(some))                            \
        {                                                                   \
        }                                                                   \
                                                                            \
        Option& operator=(Option const& some) = default;                    \
        Option& operator=(Option&& some) noexcept = default;                \
                                                                            \
        Option& operator=(None none) noexcept                               \
        {                                                                   \
            OptionalPointer<type>::operator=(none);                         \
            return *this;                                                   \
        }                                                                   \
                                                                            \
        Option& operator=(Some<type> const& some)                           \
        {                                                                   \
            OptionalPointer<type>::operator=(some);                         \
            return *this;                                                   \
        }                                                                   \
                                                                            \
        Option& operator=(Some<type>&& some) noexcept                       \
        {                                                                   \
            OptionalPointer<type>::operator=(std::move(some));              \
            return *this;                                                   \
        }                                                                   \
    }

MAKE_OPTION_PTR(T*);
MAKE_OPTION_PTR(std::unique_ptr<T>);
MAKE_OPTION_PTR(std::shared_ptr<T>);
} // namespace detail

template <typename T>
constexpr auto Some(T&& arg)
{
    return detail::Some(std::forward<T>(arg));
}

template <typename T>
constexpr auto Some(T* arg)
{
    return detail::Some(arg);
}

constexpr auto None() { return detail::None{}; }

template <typename T>
using Option = detail::Option<type_trait::DecayedNonReferenceT<T>>;
