#ifndef _BINARY_HPP_
#define _BINARY_HPP_

// Copyright (c) 2009 Roger Pate. See LICENSE for details.

namespace binary {
namespace detail {

typedef unsigned long Luint;

template<Luint> struct binary_guard {/*invalid case*/};
template<> struct binary_guard<0> { enum { value = 0 }; };
template<> struct binary_guard<1> { enum { value = 1 }; };

template<Luint N, Luint Base>
struct binary_from_base {
  enum { value = binary_from_base<N / Base, Base>::value * 2 + binary_guard<N % Base>::value };
};
template<Luint Base>
struct binary_from_base<0, Base> {
  enum { value = 0 };
};

template<Luint N, Luint Base>
struct can_be {
  enum { value = (N % Base <= 1) && can_be<N / Base, Base>::value };
};
template<Luint Base>
struct can_be<0, Base> {
  enum { value = true };
};

template<Luint N>
struct get_base {
  enum {
    can_be_dec = can_be<N, 10>::value,
    can_be_oct = can_be<N,  8>::value,
    value = can_be_dec ? 10 : 8
  };
  typedef char static_assert_bases[can_be_dec != can_be_oct];
};

} // detail::

template<detail::Luint N>
struct binary {
  enum {
    base = detail::get_base<N>::value,
    value = detail::binary_from_base<N, base>::value
  };
};

} // binary::

#endif // _BINARY_HPP_
