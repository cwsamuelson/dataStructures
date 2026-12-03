#pragma once

// Portable spellings for attributes and language features that not every
// compiler (or language mode) supports.

// `[[clang::lifetimebound]]`: diagnoses dangling references, where supported.
#if defined(__has_cpp_attribute)
#  if __has_cpp_attribute(clang::lifetimebound)
#    define FLP_LIFETIMEBOUND [[clang::lifetimebound]]
#  endif
#endif
#ifndef FLP_LIFETIMEBOUND
#  define FLP_LIFETIMEBOUND
#endif

// `= delete("reason")` is C++26.  Earlier modes get a plain `= delete`.
#ifdef __cpp_deleted_function
#  define FLP_DELETE_BECAUSE(reason) delete(reason)
#else
#  define FLP_DELETE_BECAUSE(reason) delete
#endif
