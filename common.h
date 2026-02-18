#pragma once

#include <type_traits>

namespace type_trait
{
template <typename T>
struct DecayedNonReference {
    static_assert(!std::is_reference_v<T>);
    using type = std::decay_t<T>;
};

template <typename T>
using DecayedNonReferenceT = typename DecayedNonReference<T>::type;
} // namespace type_trait
