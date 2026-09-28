// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_fft1dBatched_i32f_c32fc_o32fc_priv.h"

int32_t FFTLIB_fft1dBatched_i32f_c32fc_o32fc_getHandleSize(FFTLIB_fft1dBatched_i32f_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   int32_t privBufSize = sizeof(FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs);
   return privBufSize;
}

FFTLIB_STATUS
FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_checkParams(FFTLIB_kernelHandle         handle,
                                                      const FFTLIB_bufParams1D_t *bufParamsX,
                                                      const FFTLIB_bufParams1D_t *bufParamsW,
                                                      const FFTLIB_bufParams1D_t *bufParamsXFFT,
                                                      const FFTLIB_bufParams1D_t *bufParamsSf,
                                                      const FFTLIB_bufParams1D_t *bufParamsY,
                                                      const FFTLIB_fft1dBatched_i32f_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_checkParams\n");
#endif
   if ((handle == NULL) || (bufParamsX == NULL) || (bufParamsW == NULL) || (bufParamsXFFT == NULL) ||
       (bufParamsSf == NULL) || (bufParamsY == NULL) || (pKerInitArgs == NULL)) {
      status = FFTLIB_ERR_NULL_POINTER;
   }
   else if ((bufParamsX->data_type != FFTLIB_FLOAT32) || (bufParamsW->data_type != FFTLIB_FLOAT32) ||
            (bufParamsXFFT->data_type != FFTLIB_FLOAT32) || (bufParamsSf->data_type != FFTLIB_FLOAT32) ||
            (bufParamsY->data_type != FFTLIB_FLOAT32)) {
      status = FFTLIB_ERR_INVALID_TYPE;
   }
   else if ((pKerInitArgs->funcStyle != FFTLIB_FUNCTION_NATC) &&
            (pKerInitArgs->funcStyle != FFTLIB_FUNCTION_OPTIMIZED)) {
      status = FFTLIB_ERR_INVALID_VALUE;
   }
   else if ((pKerInitArgs->outmode != 0) && (pKerInitArgs->outmode != 1)) {
      status = FFTLIB_ERR_INVALID_OUTMODE;
   }
   else if (bufParamsX->dim_x != bufParamsW->dim_x || bufParamsX->dim_x != bufParamsY->dim_x) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if ((pKerInitArgs->numPoints & 1U) != 0U) { /* Number of real points must be even */
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if ((pKerInitArgs->numPoints < 4U) || (pKerInitArgs->numChannels == 0U)) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsX->dim_x < pKerInitArgs->numPoints * pKerInitArgs->numChannels) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsXFFT->dim_x < pKerInitArgs->numPoints * pKerInitArgs->numChannels) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else {
      /* Check if number of pts is a power of 2 || power of 3 || power of 5 */
      uint32_t temp = pKerInitArgs->numPoints / 2U; // Get actual numPoints
      uint32_t i;

      for (i = 0; i < 32U && (temp % 5U == 0U); ++i) {
         temp /= 5U;
      }
      for (i = 0; i < 32U && (temp % 3U == 0U); ++i) {
         temp /= 3U;
      }
      for (i = 0; i < 32U && (temp % 2U == 0U); ++i) {
         temp /= 2U;
      }

      if (temp != 1) {
         status = FFTLIB_ERR_INVALID_DIMENSION; // Has prime factors other than 2, 3 and 5
      }
   }
   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                    const FFTLIB_F32 *restrict pX,
                                                                    const FFTLIB_F32 *restrict pW,
                                                                    const FFTLIB_F32 *restrict pXFFT,
                                                                    const FFTLIB_F32 *restrict pSf,
                                                                    const FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS status;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_checkParams\n");
#endif
   if ((pX == NULL) || (pW == NULL) || (pXFFT == NULL) || (pSf == NULL) || (pY == NULL)) {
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
FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init(FFTLIB_kernelHandle                                  handle,
                                          const FFTLIB_bufParams1D_t                          *bufParamsX,
                                          const FFTLIB_bufParams1D_t                          *bufParamsW,
                                          const FFTLIB_bufParams1D_t                          *bufParamsXFFT,
                                          const FFTLIB_bufParams1D_t                          *bufParamsSf,
                                          const FFTLIB_bufParams1D_t                          *bufParamsY,
                                          const FFTLIB_fft1dBatched_i32f_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS                                  status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init\n");
#endif
   pKerPrivArgs->initArgs = *pKerInitArgs;
   pKerPrivArgs->numPoints   = pKerInitArgs->numPoints;
   pKerPrivArgs->numChannels = pKerInitArgs->numChannels;

   if (pKerInitArgs->funcStyle == FFTLIB_FUNCTION_NATC) {
      FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_InitArgs fftInitArgs;
      fftInitArgs.funcStyle   = FFTLIB_FUNCTION_NATC;
      fftInitArgs.numPoints   = pKerInitArgs->numPoints >> 1;
      fftInitArgs.numChannels = pKerInitArgs->numChannels;

      status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_init((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, bufParamsX,
                                                          bufParamsW, bufParamsXFFT, &fftInitArgs);
      if (status == FFTLIB_SUCCESS) {
         pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_cn;
      }
   }
   else {
      status = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_ci(handle, bufParamsX, bufParamsW, bufParamsXFFT, bufParamsSf,
                                                            bufParamsY, pKerInitArgs);
      if (status == FFTLIB_SUCCESS) {
         if (pKerInitArgs->outmode == 1) {
            if (pKerPrivArgs->rem == 0U) {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci;
            }
            else if (pKerPrivArgs->SEBlocks > 0U) {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_nonPowOf2_exec_ci;
            }
            else {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_small_exec_ci;
            }
         }
         else {
            if (pKerPrivArgs->rem == 0U) {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci;
            }
            else if (pKerPrivArgs->SEBlocks > 0U) {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_nonPowOf2_exec_ci;
            }
            else {
               pKerPrivArgs->execute = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_small_exec_ci;
            }
         }
      }
   }
   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec(FFTLIB_kernelHandle handle,
                                                        FFTLIB_F32 *restrict pX,
                                                        FFTLIB_F32 *restrict pW,
                                                        FFTLIB_F32 *restrict pXFFT,
                                                        FFTLIB_F32 *restrict pSf,
                                                        FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                                  status;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec\n");
#endif
   status = pKerPrivArgs->execute(handle, pX, pW, pXFFT, pSf, pY);

   return status;
}
