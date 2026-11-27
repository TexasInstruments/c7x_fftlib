// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_PERMUTE_H_
#define FFTLIB_PERMUTE_H_ 1

#include "FFTLIB_types.h" /* c7x.h: __C7X_VEC_SIZE_BYTES__ */

/* Shared permute controls and sign masks, defined once in FFTLIB_permute.cpp.
 * Include this header only in kernels that use them. The permute controls are
 * for __permute_cntrl on 64-bit (cfloat) lanes. */

// clang-format off

#if __C7X_VEC_SIZE_BYTES__ == 64
/* cfloat lanes [4, 5, 6, 7, 0, 1, 2, 3]: swap the 256-bit halves */
extern const c7x::uchar_vec FFTLIB_permCtrlSwapHalves;
/* cfloat lanes [2, 3, 0, 1, 6, 7, 4, 5]: swap adjacent pairs */
extern const c7x::uchar_vec FFTLIB_permCtrlSwapPairs;
/* cfloat lanes [0, 2, 1, 3, 4, 6, 5, 7]: 4-point bit reversal within each half */
extern const c7x::uchar_vec FFTLIB_permCtrlBitRev4;
/* float sign masks: +1 x 8, -1 x 8 */
extern const c7x::float_vec FFTLIB_signHalves;
/* (+1 x 4, -1 x 4) x 2 */
extern const c7x::float_vec FFTLIB_signQuads;
/* (+1, +1, -1, -1) x 4 */
extern const c7x::float_vec FFTLIB_signPairs;
#elif __C7X_VEC_SIZE_BYTES__ == 32
/* cfloat lanes [2, 3, 0, 1]: swap the 128-bit halves */
extern const c7x::uchar_vec FFTLIB_permCtrlSwapHalves;
/* cfloat lanes [0, 1, 2, 3]: identity, used with the two-source permutes */
extern const c7x::uchar_vec FFTLIB_permCtrlIdentity;
/* float sign masks: +1 x 4, -1 x 4 */
extern const c7x::float_vec FFTLIB_signHalves;
/* (+1, +1, -1, -1) x 2 */
extern const c7x::float_vec FFTLIB_signPairs;
#endif // #if __C7X_VEC_SIZE_BYTES__

// clang-format on

#endif /* FFTLIB_PERMUTE_H_ */
