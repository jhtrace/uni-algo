/* C++ Standard Library wrapper for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#ifndef UNI_ALGO_INTERNAL_SIMD_GRAPHEME_CLASSES_H_UAIH
#define UNI_ALGO_INTERNAL_SIMD_GRAPHEME_CLASSES_H_UAIH

// Classes of code points for the vectorized grapheme cluster boundaries, see simd_grapheme.h
// Every class is a set of Grapheme_Cluster_Break and Indic_Conjunct_Break values
// that behave the same way in the rules that the vectorized code handles.

namespace una::detail::simd {

inline constexpr unsigned char gc_plain    = 0;  // Other without InCB (also the first part of the rules for LV and LVT)
inline constexpr unsigned char gc_ctrl     = 1;  // Control, LF
inline constexpr unsigned char gc_ext      = 2;  // Extend
inline constexpr unsigned char gc_ext_link = 3;  // Extend with InCB=Linker
inline constexpr unsigned char gc_ext_cb   = 4;  // Extend with InCB=Extend
inline constexpr unsigned char gc_zwj      = 5;  // ZWJ (InCB=Extend)
inline constexpr unsigned char gc_spm      = 6;  // SpacingMark
inline constexpr unsigned char gc_cons     = 7;  // Other with InCB=Consonant
inline constexpr unsigned char gc_ep       = 8;  // Extended_Pictographic
inline constexpr unsigned char gc_lv       = 9;  // LV
inline constexpr unsigned char gc_lvt      = 10; // LVT
inline constexpr unsigned char gc_spec     = 11; // everything else: the portable code is used

} // namespace una::detail::simd

#endif // UNI_ALGO_INTERNAL_SIMD_GRAPHEME_CLASSES_H_UAIH
