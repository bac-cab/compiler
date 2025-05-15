#pragma once

#include <algorithm>
#include <cstddef>
#include <type_traits>

namespace typelist {

struct dont_insert_t;

template <typename... Types>
struct Typelist {};

template <typename... Ts, typename... Us>
constexpr bool operator==(Typelist<Ts...>, Typelist<Us...>) {
    return false;
}

template <typename... Ts>
constexpr bool operator==(Typelist<Ts...>, Typelist<Ts...>) {
    return true;
}

template <typename... Ts, typename... Us>
constexpr bool operator!=(Typelist<Ts...> lhs, Typelist<Us...> rhs) {
    return !(lhs == rhs);
}

template <typename... Types>
constexpr size_t size(Typelist<Types...>) {
    return sizeof...(Types);
}

template <typename Head, typename... Tail>
constexpr auto pop_front(Typelist<Head, Tail...>) {
    return Typelist<Tail...>();
}

template <typename T, typename... Types>
constexpr auto push_front(Typelist<Types...>) {
    return Typelist<T, Types...>();
}

template <typename T, typename... Types>
constexpr size_t find(Typelist<Types...>) {
    bool b[] = {std::is_same<T, Types>::value...};
    return std::find(b, b + sizeof...(Types), true) - b;
}

template <typename T, typename... Types>
constexpr bool contains(Typelist<Types...> t) {
    return find<T>(t) != size(t);
}

template <template <typename> typename F, typename... Types>
constexpr size_t find_if(Typelist<Types...>) {
    bool b[] = {F<Types>::value...};
    return std::find(b, b + sizeof...(Types), true) - b;
}

namespace {

template <typename Sequence>
struct get_impl;

template <size_t... Indices>
struct get_impl<std::index_sequence<Indices...>> {
    template <typename T>
    static constexpr std::type_identity<T> dummy(decltype(Indices,
                                                          (void *)nullptr)...,
                                                 T *, ...) {
        return {};
    }
};

};  // namespace

template <size_t Index, typename... Types>
    requires(Index < sizeof...(Types))
constexpr auto at(Typelist<Types...>) {
    return get_impl<std::make_index_sequence<Index>>::dummy(
        (Types *)nullptr...);
}

template <typename T, typename... Types>
constexpr auto push_back(Typelist<Types...>) {
    return Typelist<Types..., T>();
}

template <typename... Types>
constexpr auto back(Typelist<Types...> typelist) {
    return at<size(typelist) - 1>(typelist);
}

namespace {

template <typename Sequence>
struct generate_impl;

template <size_t... Indices>
struct generate_impl<std::index_sequence<Indices...>> {
    template <typename T>
    static constexpr auto generate_helper() {
        return Typelist<
            std::remove_reference_t<decltype(Indices, std::declval<T>())>...>();
    }
};

};  // namespace

template <size_t N, typename T>
constexpr auto generate() {
    return generate_impl<std::make_index_sequence<N>>::template generate_helper<
        T>();
}

template <typename... Ts, typename... Us>
constexpr auto concat(Typelist<Ts...>, Typelist<Us...>) {
    return Typelist<Ts..., Us...>();
}

namespace {

template <typename... Types, size_t... Indices>
constexpr auto reverse_helper(Typelist<Types...> t,
                              std::index_sequence<Indices...>) {
    return Typelist<typename decltype(at<size(t) - 1 - Indices>(t))::type...>();
}

};  // namespace

template <typename... Types>
constexpr auto reverse(Typelist<Types...> t) {
    return reverse_helper(t, std::make_index_sequence<size(t)>());
}

template <typename... Types>
constexpr auto pop_back(Typelist<Types...> T) {
    return reverse(pop_front(reverse(T)));
}

template <template <typename> typename F, typename... Types>
constexpr auto transform(Typelist<Types...>) {
    return Typelist<typename F<Types>::type...>();
}

namespace {

template <template <typename> typename F, typename... Types>
struct FilteredTypelist {};

template <template <typename> typename F, typename T, typename... Types>
constexpr auto operator>>(FilteredTypelist<F, Types...>,
                          std::type_identity<T>) {
    return std::conditional_t<F<T>::value, FilteredTypelist<F, Types..., T>,
                              FilteredTypelist<F, Types...>>();
}

template <template <typename> typename F, typename... Types>
constexpr auto TypelistFromFilteredTypelist(FilteredTypelist<F, Types...>) {
    return Typelist<Types...>();
}

};  // namespace

template <template <typename> typename F, typename... Types>
constexpr auto filter(Typelist<Types...>) {
    return TypelistFromFilteredTypelist(
        (FilteredTypelist<F>() >> ... >> std::type_identity<Types>()));
}

namespace {

template <typename... Types>
struct UniqueTypelist {};

template <typename T, typename Head, typename... Tail>
constexpr auto operator<<(UniqueTypelist<Head, Tail...>,
                          std::type_identity<T>) {
    return UniqueTypelist<T, Head, Tail...>();
}

template <typename T, typename... Tail>
constexpr auto operator<<(UniqueTypelist<T, Tail...>, std::type_identity<T>) {
    return UniqueTypelist<T, Tail...>();
}

template <typename T>
constexpr auto operator<<(UniqueTypelist<>, std::type_identity<T>) {
    return UniqueTypelist<T>();
}

template <typename... Types>
constexpr auto TypelistFromUniqueTypelist(UniqueTypelist<Types...>) {
    return Typelist<Types...>();
}

};  // namespace

/*
use a helper UniqueTypelist struct that doesn't allow neighboring types to be
the same. do in reverse order because we can't deduce the last type
 */
template <typename... Types>
constexpr auto unique(Typelist<Types...>) {
    return reverse(TypelistFromUniqueTypelist(
        (UniqueTypelist<>() << ... << std::type_identity<Types>())));
}

namespace {

template <template <typename, typename> typename Comp, typename... Ts,
          typename... Us>
constexpr bool is_sorted_helper(Typelist<Ts...>, Typelist<Us...>) {
    return (... & !Comp<Us, Ts>::value);
}

};  // namespace

template <template <typename, typename> typename Comp>
constexpr bool is_sorted(Typelist<>) {
    return true;
}

template <template <typename, typename> typename Comp, typename Head,
          typename... Tail>
constexpr bool is_sorted(Typelist<Head, Tail...> initial) {
    using last_type = typename decltype(back(initial))::type;
    auto first = push_front<Head>(initial);
    auto second = push_back<last_type>(initial);
    return is_sorted_helper<Comp>(first, second);
}

template <template <typename, typename> typename Comp, typename T,
          typename... Ts, typename... Us>
constexpr auto merge(Typelist<T, Ts...>, Typelist<Us...>) {
    return push_front<T>(merge<Comp>(Typelist<Ts...>(), Typelist<Us...>()));
}

template <template <typename, typename> typename Comp, typename... Us>
constexpr auto merge(Typelist<>, Typelist<Us...>) {
    return Typelist<Us...>();
}

template <template <typename, typename> typename Comp, typename T, typename U,
          typename... Ts, typename... Us>
    requires(Comp<U, T>::value)
constexpr auto merge(Typelist<T, Ts...>, Typelist<U, Us...>) {
    return push_front<U>(merge<Comp>(Typelist<T, Ts...>(), Typelist<Us...>()));
}

namespace {

template <size_t N, typename T, typename U>
struct SplitTypelist {};

template <size_t N, typename... Ts, typename... Us>
struct SplitTypelist<N, Typelist<Ts...>, Typelist<Us...>> {
    using pair_from_this = std::pair<Typelist<Ts...>, Typelist<Us...>>;
};

template <size_t N, typename... Ts, typename... Us, typename T>
constexpr auto operator>>(SplitTypelist<N, Typelist<Ts...>, Typelist<Us...>>,
                          std::type_identity<T>) {
    return std::conditional_t<
        sizeof...(Ts) < N / 2,
        SplitTypelist<N, Typelist<T, Ts...>, Typelist<Us...>>,
        SplitTypelist<N, Typelist<Ts...>, Typelist<Us..., T>>>();
}

};  // namespace

template <typename... Types>
constexpr auto split(Typelist<Types...>) {
    return typename decltype((
        SplitTypelist<sizeof...(Types), Typelist<>, Typelist<>>() >> ... >>
        std::type_identity<Types>()))::pair_from_this();
}

template <template <typename, typename> typename Comp, typename... Types>
constexpr auto stable_sort(Typelist<Types...> T) {
    if constexpr (size(T) <= 1) {
        return T;
    }
    auto [T1, T2] = split(T);
    return merge<Comp>(stable_sort<Comp>(T1), stable_sort<Comp>(T2));
}

template <typename... Types>
constexpr auto apply(auto fun, Typelist<Types...>) {
    return fun(Types{}...);
}

template <typename... Types>
constexpr auto foreach (auto fun, Typelist<Types...>) {
    (fun(Types{}), ...);
}

}  // namespace typelist
