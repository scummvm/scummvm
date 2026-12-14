/* Written by scripts/ngi_import_ode.py (not part of upstream). The ODE 0.5 / OPCODE 1.3 sources are old third-party
 * code kept as upstream wrote it; this quiets the diagnostics ScummVM's flags raise on them. Included first by every .cpp. */

#ifndef NGI_ODE_DIAG_H
#define NGI_ODE_DIAG_H

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wcast-qual"
#pragma clang diagnostic ignored "-Wshadow"
#pragma clang diagnostic ignored "-Wwritable-strings"
#pragma clang diagnostic ignored "-Woverloaded-virtual"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-parameter"
#pragma clang diagnostic ignored "-Wunused-value"
#pragma clang diagnostic ignored "-Wignored-qualifiers"
#pragma clang diagnostic ignored "-Wmisleading-indentation"
#pragma clang diagnostic ignored "-Wswitch"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#pragma clang diagnostic ignored "-Wshift-negative-value"
#if defined(__has_warning)
#if __has_warning("-Wdeprecated-copy")
#pragma clang diagnostic ignored "-Wdeprecated-copy"
#endif
#if __has_warning("-Wkeyword-macro")
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif
#if __has_warning("-Wglobal-constructors")
#pragma clang diagnostic ignored "-Wglobal-constructors"
#endif
#if __has_warning("-Wundefined-bool-conversion")
#pragma clang diagnostic ignored "-Wundefined-bool-conversion"
#endif
#if __has_warning("-Wnull-dereference")
#pragma clang diagnostic ignored "-Wnull-dereference"
#endif
#if __has_warning("-Wnontrivial-memcall")
#pragma clang diagnostic ignored "-Wnontrivial-memcall"
#endif
#endif
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wcast-qual"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wwrite-strings"
#pragma GCC diagnostic ignored "-Woverloaded-virtual"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-parameter"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wignored-qualifiers"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wswitch"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#pragma GCC diagnostic ignored "-Wshift-negative-value"
#pragma GCC diagnostic ignored "-Wdeprecated-copy"
#pragma GCC diagnostic ignored "-Wclass-memaccess"
#endif

#endif
