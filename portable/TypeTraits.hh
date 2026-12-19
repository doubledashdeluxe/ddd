#pragma once

namespace TypeTraits {

template <bool Cond, typename T = void>
struct EnableIf {};

template <typename T>
struct EnableIf<true, T> {
    typedef T type;
};

template <typename T>
struct RemoveCV {
    typedef T type;
};

template <typename T>
struct RemoveCV<const T> {
    typedef T type;
};

template <typename T>
struct RemoveCV<volatile T> {
    typedef T type;
};

template <typename T>
struct RemoveCV<const volatile T> {
    typedef T type;
};

template <typename T>
struct IsRegOptimized {
#ifdef __CWCC__
    static const bool value = !__builtin_passbyaddress(T);
#else
    static const bool value = false;
#endif
};

template <typename T>
struct IsGPROptimized {
    static const bool value = IsRegOptimized<T>::value;
};

template <>
struct IsGPROptimized<float> {
    static const bool value = false;
};

template <>
struct IsGPROptimized<double> {
    static const bool value = false;
};

#if defined(__CWCC__) && (defined(__PPCGEKKO__) || defined(__PPCBROADWAY__))
template <>
struct IsGPROptimized<__vec2x32float__> {
    static const bool value = false;
};
#endif

template <typename T>
struct IsFPROptimized {
    static const bool value = IsRegOptimized<T>::value && !IsGPROptimized<T>::value;
};

} // namespace TypeTraits
