// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_ifft1d_i32fc_c32fc_o32f_priv.h"

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32f_exec_cn(FFTLIB_kernelHandle handle,
                                       FFTLIB_F32         *pX,
                                       FFTLIB_F32         *pW,
                                       FFTLIB_F32         *pXFFT,
                                       FFTLIB_F32         *pSf,
                                       FFTLIB_F32         *pY)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *) handle;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;
   uint32_t      numPoints;

   {
      numPoints            = pKerPrivArgs->numPoints;
      uint32_t i           = 0;
      float    var0Real    = 0.0f;
      float    var0Imag    = 0.0f;
      float    temp0Real   = 0.0f;
      float    temp0Imag   = 0.0f;

      float var1Real  = 0.0f;
      float var1Imag  = 0.0f;
      float temp1Real = 0.0f;
      float temp1Imag = 0.0f;

      uint32_t N_2 = numPoints >> 1;

      /* printf ("\nDebug!!\n"); */
      for (i = 0; i < N_2; i++) {
         var0Real  = pX[2 * i];
         var0Imag  = pX[2 * i + 1];
         temp0Real = var0Real * pSf[2 * i] - (var0Imag * pSf[2 * i + 1]);
         temp0Imag = var0Real * pSf[2 * i + 1] + (var0Imag * pSf[2 * i]);

         /* printf ("var0Real = %0.2f, var0Imag = %0.2f\n", var0Real, var0Imag);
          */
         /* printf ("temp0Real = %0.2f, temp0Imag = %0.2f\n", temp0Real,
          * temp0Imag); */

         var1Real  = pX[2 * i + numPoints];
         var1Imag  = pX[2 * i + 1 + numPoints];
         temp1Real = var1Real * pSf[2 * i + numPoints] - (var1Imag * pSf[2 * i + 1 + (numPoints)]);
         temp1Imag = var1Real * pSf[2 * i + 1 + numPoints] + (var1Imag * pSf[2 * i + numPoints]);

         /* printf ("var1Real = %0.2f, var1Imag = %0.2f\n", var1Real, var1Imag);
          */
         /* printf ("temp1Real = %0.2f, temp1Imag = %0.2f\n", temp1Real,
          * temp1Imag); */

         pXFFT[2 * i]     = temp0Real + temp1Real;
         pXFFT[2 * i + 1] = temp0Imag + temp1Imag;
      }

      /* printf ("\nXFFT_cn:\n"); */
      /* for (i = 0; i < numPoints; i++) { */
      /*    printf ("%.2f ", pXFFT[i]); */
      /* } */

      FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec_cn((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pXFFT, pW, pY);
   }

   return (status);
}
