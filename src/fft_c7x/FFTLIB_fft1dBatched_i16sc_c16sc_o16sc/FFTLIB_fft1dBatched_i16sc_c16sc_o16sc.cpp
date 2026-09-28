// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_priv.h"

int32_t
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_getHandleSize(FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs)
{
   int32_t privBufSize = sizeof(FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs);
   return privBufSize;
}

FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_checkParams(
    FFTLIB_kernelHandle                                   handle,
    const FFTLIB_bufParams1D_t                           *bufParamsX,
    const FFTLIB_bufParams1D_t                           *bufParamsW,
    const FFTLIB_bufParams1D_t                           *bufParamsY,
    const FFTLIB_bufParams1D_t                           *bufParamsShift,
    const FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_checkParams\n");
#endif
   if ((handle == NULL) || (bufParamsX == NULL) || (bufParamsW == NULL) || (bufParamsY == NULL) ||
       (bufParamsShift == NULL) || (pKerInitArgs == NULL)) {
      status = FFTLIB_ERR_NULL_POINTER;
   }
   else if ((bufParamsX->data_type != FFTLIB_INT16) || (bufParamsW->data_type != FFTLIB_INT16) ||
            (bufParamsY->data_type != FFTLIB_INT16)) {
      status = FFTLIB_ERR_INVALID_TYPE;
   }
   else if (bufParamsShift->data_type != FFTLIB_UINT32) {
      status = FFTLIB_ERR_INVALID_TYPE;
   }
   else if ((pKerInitArgs->funcStyle != FFTLIB_FUNCTION_NATC) &&
            (pKerInitArgs->funcStyle != FFTLIB_FUNCTION_OPTIMIZED)) {
      status = FFTLIB_ERR_INVALID_VALUE;
   }
   else if ((pKerInitArgs->numPoints < 2U) || (pKerInitArgs->numChannels == 0U)) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsX->dim_x != bufParamsY->dim_x) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsX->dim_x < pKerInitArgs->numPoints * pKerInitArgs->numChannels * 2U) {
      /* In general, dim_x == numPoints*numChannels*2. However, optimized
       * kernel requires dim_x to be atleast MIN_TOTAL_POINTS*2. Hence, for
       * small values of numPoints*numChannels, dim_x could be greater than
       * numPoints*numChannels*2 */
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsX->dim_x < (FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_MIN_TOTAL_POINTS * 2U)) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsW->dim_x != pKerInitArgs->numPoints * 2U) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if ((((1U << (bufParamsShift->dim_x * 2U)) * 2U) != bufParamsW->dim_x) &&      /* check for powers of 4 */
            (((1U << (bufParamsShift->dim_x * 2U)) * 2U * 2U) != bufParamsW->dim_x)) { /* check for powers of 2 */
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else {
      /* No action required */
   }
   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                     const int16_t *restrict pX,
                                                                     const int16_t *restrict pW,
                                                                     const int16_t *restrict pY,
                                                                     const uint32_t *restrict pShift)
{
   FFTLIB_STATUS status;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_checkParams\n");
#endif
   if ((pX == NULL) || (pW == NULL) || (pY == NULL) || (pShift == NULL)) {
      status = FFTLIB_ERR_NULL_POINTER;
   }
   else if (((uint64_t) pX) & 0xFu) {               /* pX must be 16-byte aligned for a */
      status = FFTLIB_ERR_NOT_ALIGNED_PTRS_STRIDES; /* streaming engine
                                                       configuration         */
   }
   else {
      status = FFTLIB_SUCCESS;
   }
   return status;
}

FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init(FFTLIB_kernelHandle                                   handle,
                                           const FFTLIB_bufParams1D_t                           *bufParamsX,
                                           const FFTLIB_bufParams1D_t                           *bufParamsW,
                                           const FFTLIB_bufParams1D_t                           *bufParamsY,
                                           const FFTLIB_bufParams1D_t                           *bufParamsShift,
                                           const FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS                                   status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init\n");
#endif
   pKerPrivArgs->initArgs    = *pKerInitArgs;
   pKerPrivArgs->numPoints   = pKerInitArgs->numPoints;
   pKerPrivArgs->numChannels = pKerInitArgs->numChannels;

   if (pKerInitArgs->funcStyle == FFTLIB_FUNCTION_NATC) {
      pKerPrivArgs->execute = FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_cn;
   }
   else {
      status = FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_ci(handle, bufParamsX, bufParamsW, bufParamsY, bufParamsShift,
                                                             pKerInitArgs);
      if (status == FFTLIB_SUCCESS) {
         pKerPrivArgs->execute = FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci;
      }
   }
   return status;
}

FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec(FFTLIB_kernelHandle handle,
                                           int16_t *restrict pX,
                                           int16_t *restrict pW,
                                           int16_t *restrict pY,
                                           uint32_t *restrict pShift)
{
   FFTLIB_STATUS                                   status;
   FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec\n");
#endif
   status = pKerPrivArgs->execute(handle, pX, pW, pY, pShift);

   return status;
}
