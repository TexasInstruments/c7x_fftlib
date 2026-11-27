// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_priv.h"

int32_t
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_getHandleSize(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   int32_t privBufSize = sizeof(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs);
   return privBufSize;
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init_checkParams(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init_checkParams\n");
#endif
   if ((handle == NULL) || (bufParamsX == NULL) || (bufParamsW == NULL) || (bufParamsY == NULL) ||
       (pKerInitArgs == NULL)) {
      status = FFTLIB_ERR_NULL_POINTER;
   }
   else if ((bufParamsX->data_type != FFTLIB_FLOAT32) || (bufParamsW->data_type != FFTLIB_FLOAT32) ||
            (bufParamsY->data_type != FFTLIB_FLOAT32)) {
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
   else if (bufParamsX->dim_x < pKerInitArgs->numPoints * pKerInitArgs->numChannels * 2) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else if (bufParamsW->dim_x != pKerInitArgs->numPoints * 2) {
      status = FFTLIB_ERR_INVALID_DIMENSION;
   }
   else {
      /* Check if number of pts is a power of 2 || power of 3 || power of 5 */
      uint32_t temp = pKerInitArgs->numPoints;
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

FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                      const FFTLIB_F32 *restrict pX,
                                                                      const FFTLIB_F32 *restrict pW,
                                                                      const FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS status;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_checkParams\n");
#endif
   if ((pX == NULL) || (pW == NULL) || (pY == NULL)) {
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
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init(FFTLIB_kernelHandle                                    handle,
                                            const FFTLIB_bufParams1D_t                            *bufParamsX,
                                            const FFTLIB_bufParams1D_t                            *bufParamsW,
                                            const FFTLIB_bufParams1D_t                            *bufParamsY,
                                            const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS                                    status = FFTLIB_SUCCESS;
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init\n");
#endif
   pKerPrivArgs->initArgs = *pKerInitArgs;
   pKerPrivArgs->numPoints   = pKerInitArgs->numPoints;
   pKerPrivArgs->numChannels = pKerInitArgs->numChannels;

   if (pKerInitArgs->funcStyle == FFTLIB_FUNCTION_NATC) {
      pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_cn;
   }
   else {
      uint32_t numPoints       = pKerInitArgs->numPoints;
      uint32_t numChannels     = pKerInitArgs->numChannels;
      uint32_t numRadix5Stages = 0;
      uint32_t numRadix3Stages = 0;
      uint32_t numRadix4Stages = 0;
      uint32_t numRadix2Stages = 0;

      uint32_t stageTemp = numPoints;
      while (stageTemp > 1U) {
         if (stageTemp % 5U == 0U) {
            numRadix5Stages++;
            stageTemp /= 5U;
         }
         else if (stageTemp % 3U == 0U) {
            numRadix3Stages++;
            stageTemp /= 3U;
         }
         else if (stageTemp % 4U == 0U) {
            numRadix4Stages++;
            stageTemp /= 4U;
         }
         else if (stageTemp % 2U == 0U) {
            numRadix2Stages++;
            stageTemp /= 2U;
         }
      }

      pKerPrivArgs->numRadix5Stages = numRadix5Stages;
      pKerPrivArgs->numRadix3Stages = numRadix3Stages;
      pKerPrivArgs->numRadix4Stages = numRadix4Stages;
      pKerPrivArgs->numRadix2Stages = numRadix2Stages;
      pKerPrivArgs->scale           = 1.0f / numPoints;

      /* Power-of-2 sizes supported by the radix-4/radix-2 kernel use it directly */
      if (((numPoints & (numPoints - 1U)) == 0U) &&
          (numPoints >= FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_RADIX_POW_OF_2_MIN_POINTS) &&
          ((numChannels & (numChannels - 1U)) == 0U) && (numPoints * numChannels >= 64U)) {
         pKerPrivArgs->numBitRevGrps = numChannels;
         pKerPrivArgs->bitRevPoints  = numPoints;
         status = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_init_ci(handle, bufParamsX, bufParamsW, bufParamsY,
                                                                             pKerInitArgs);
         if (status == FFTLIB_SUCCESS) {
            pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjRadixPowOf2_exec_ci;
         }
      }
#if defined(__C7504__) || defined(__C7524__)
      else if (((numPoints & (numPoints - 1U)) == 0U) && (numPoints >= 2U) && (numPoints <= 16U)) {
#else
      else if (((numPoints & (numPoints - 1U)) == 0U) && (numPoints >= 2U) && (numPoints <= 32U)) {
#endif
         pKerPrivArgs->numBitRevGrps = numChannels;
         pKerPrivArgs->bitRevPoints  = numPoints;
         status = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_init_ci(handle, bufParamsX, bufParamsW, bufParamsY,
                                                                             pKerInitArgs);
         if (status == FFTLIB_SUCCESS) {
#if defined(__C7504__) || defined(__C7524__)
            if (numPoints == 16U) {
#else
            if (numPoints == 32U) {
               pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec32_ci;
            }
            else if (numPoints == 16U) {
#endif
               pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec16_ci;
            }
            else if (numPoints == 8U) {
               pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec8_ci;
            }
            else if (numPoints == 4U) {
               pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec4_ci;
            }
            else {
               pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec2_ci;
            }
         }
      }
      else {
         status = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_init_ci(handle, bufParamsX, bufParamsW,
                                                                                bufParamsY, pKerInitArgs);
         if (status == FFTLIB_SUCCESS) {
            pKerPrivArgs->execute = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci;
         }
      }
   }
   return status;
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec(FFTLIB_kernelHandle handle,
                                            FFTLIB_F32 *restrict pX,
                                            FFTLIB_F32 *restrict pW,
                                            FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                                    status;
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;

#if FFTLIB_DEBUGPRINT
   printf("Enter FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec\n");
#endif
   status = pKerPrivArgs->execute(handle, pX, pW, pY);

   return status;
}
