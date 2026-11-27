// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_priv.h"

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_cn(FFTLIB_kernelHandle handle,
                                              FFTLIB_F32         *pX,
                                              FFTLIB_F32         *pW,
                                              FFTLIB_F32         *pXFFT,
                                              FFTLIB_F32         *pSf,
                                              FFTLIB_F32         *pY)
{
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_PrivArgs *) handle;
   uint32_t      numPoints   = pKerPrivArgs->numPoints;
   uint32_t      numChannels = pKerPrivArgs->numChannels;
   uint8_t  inMode      = pKerPrivArgs->initArgs.inMode;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   {
      uint32_t N_2 = numPoints >> 1;

      uint32_t ch;

      for (ch = 0; ch < numChannels; ch++) {
         uint32_t i         = 0;
         uint32_t c         = 0;
         uint32_t ch_stride = 0;
         uint32_t stride    = 0;

         FFTLIB_F32 temp0Real;
         FFTLIB_F32 temp0Imag;
         FFTLIB_F32 temp1Real;
         FFTLIB_F32 temp1Imag;

         FFTLIB_F32 var0Real;
         FFTLIB_F32 var0Imag;
         FFTLIB_F32 var1Real;
         FFTLIB_F32 var1Imag;

         stride    = (inMode == 0U) ? 2U * (N_2 + 1U) : 2U * numPoints;
         ch_stride = (ch * stride);
         c         = (ch * 2U * numPoints);

         for (i = 0U; i < N_2; i++) {

            /* inMode: Number of complex input points */
            /* Generate the other half(using hermitian symmetry) of the input if inMode==0 */
            if (inMode == 0U) {
               var0Real = pX[ch_stride + (2U * i)];
               var0Imag = pX[ch_stride + (2U * i) + 1U];

               uint32_t j = N_2 - i;
               var1Real   = pX[ch_stride + (2U * j)];
               var1Imag   = -pX[ch_stride + (2U * j) + 1U];
            }
            else {
               var0Real = pX[ch_stride + (2U * i)];
               var0Imag = pX[ch_stride + (2U * i) + 1U];

               var1Real = pX[ch_stride + (2U * i) + numPoints];
               var1Imag = pX[ch_stride + (2U * i) + 1 + numPoints];
            }

            temp0Real = var0Real * pSf[(2U * i)] - (var0Imag * pSf[(2 * i) + 1U]);
            temp0Imag = var0Real * pSf[(2U * i) + 1U] + (var0Imag * pSf[(2U * i)]);

            temp1Real = var1Real * pSf[(2U * i) + numPoints] - (var1Imag * pSf[(2U * i) + 1U + (numPoints)]);
            temp1Imag = var1Real * pSf[(2U * i) + 1U + numPoints] + (var1Imag * pSf[(2U * i) + numPoints]);

            pXFFT[(c >> 1U) + (2U * i)]      = temp0Real + temp1Real;
            pXFFT[(c >> 1U) + (2U * i) + 1U] = temp0Imag + temp1Imag;
         }
      }

      FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_cn((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pXFFT, pW, pY);
   }

   return (status);
}
