// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "FFTLIB_fft1d_i32f_c32fc_o32fc_priv.h"

FFTLIB_STATUS
FFTLIB_fft1d_i32f_c32fc_o32fc_exec_cn(FFTLIB_kernelHandle handle,
                                      FFTLIB_F32         *pX,
                                      FFTLIB_F32         *pW,
                                      FFTLIB_F32         *pXFFT,
                                      FFTLIB_F32         *pSf,
                                      FFTLIB_F32         *pY)
{
   FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *) handle;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;
   uint32_t      numPoints;

   {
      numPoints = pKerPrivArgs->numPoints;

      FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec_cn((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

      uint32_t i = 0;

      FFTLIB_F32 temp0Real;
      FFTLIB_F32 temp0Imag;
      FFTLIB_F32 temp1Real;
      FFTLIB_F32 temp1Imag;

      FFTLIB_F32 var0Real;
      FFTLIB_F32 var0Imag;
      FFTLIB_F32 var1Real;
      FFTLIB_F32 var1Imag;

      /* printf ("\npY natC FFT below:\n\n"); */
      /* for (i = 0; i < numPoints; i++) { */
      /*    printf ("%.2f, ", pY[i]); */
      /* } */
      /* printf ("\n\n"); */

      // we dont reach numPoints + 2 * (numPoints >> 2) in loop
      i        = (numPoints >> 2);
      var0Real = pXFFT[2U * i];
      var0Imag = pXFFT[(2U * i) + 1U];
      var1Real = pXFFT[(numPoints) - (2U * i)];
      var1Imag = pXFFT[(numPoints) - (2U * i) + 1U];

      temp0Real = (var0Real * pSf[2U * i]) - (var0Imag * pSf[(2U * i) + 1U]);
      temp0Imag = (var0Real * pSf[(2U * i) + 1U]) + (var0Imag * pSf[2U * i]);

      temp1Real = (var1Real * pSf[(2U * i) + numPoints]) + (var1Imag * pSf[(2U * i) + numPoints + 1U]);
      temp1Imag = (var1Real * pSf[(2U * i) + numPoints + 1]) - (var1Imag * pSf[(2U * i) + numPoints]);

      pY[2U * i]                            = temp0Real + temp1Real;
      pY[(2U * i) + 1U]                     = temp0Imag + temp1Imag;
      pY[(numPoints * 2U) - (2U * (i))]     = pY[2U * i];
      pY[(numPoints * 2U) - (2U * (i)) + 1] = pY[(2U * i) + 1U] * (-1.0f);

      // similarly for i = numPoints >> 1
      i = (numPoints >> 1U);

      pY[2U * i]        = pXFFT[0] - pXFFT[1];
      pY[(2U * i) + 1U] = 0;

      for (i = 0U; i < (numPoints >> 1U); i += 1) {
         /* for (i = 0; i < 16; i += 1) { */
         /* printf ("\nIteration %d\n", i); */
         var0Real = pXFFT[2U * i]; // [1]
         var0Imag = pXFFT[(2U * i) + 1U];
         var1Real = pXFFT[(numPoints) - (2U * i)];
         var1Imag = pXFFT[(numPoints) - (2U * i) + 1U];

         /* printf ("var0Real = %0.2f, var0Imag = %0.2f\n", var0Real, var0Imag);
          */
         /* printf ("var1Real = %0.2f, var1Imag = %0.2f\n", var1Real, var1Imag);
          */
         // A*X
         /* temp0Real = pY[2 * i] * pSf[2 * i] - (pY[2 * i + 1] * pSf[2 * i +
          * 1]); */
         /* temp0Imag = pY[2 * i] * pSf[2 * i + 1] + (pY[2 * i + 1] * pSf[2 *
          * i]); */

         temp0Real = (var0Real * pSf[2U * i]) - ((var0Imag * pSf[(2U * i) + 1U]));
         temp0Imag = (var0Real * pSf[(2U * i) + 1U]) + ((var0Imag * pSf[2U * i]));

         /* printf ("temp0Real = %0.2f, temp0Imag = %0.2f\n", temp0Real, */
         /*         temp0Imag); */
         /* printf ("temp2Real = %0.2f, temp2Imag = %0.2f\n", temp2Real, */
         /*         temp2Imag); */
         // B*X'[N-k]
         if (!i) {
            temp1Real = ((pXFFT[0] * pSf[(2U * numPoints) - (2U * i) - 2U]) +
                         (pXFFT[1] * pSf[(2U * numPoints) - (2U * i) - 2U + 1U]));
            temp1Imag = ((pXFFT[0] * pSf[(2U * numPoints) - (2U * i) - 2U]) -
                         (pXFFT[1] * pSf[(2U * numPoints) - (2U * i) - 2U + 1U]));
         }
         else {
            /* temp1Real = */
            /*     pY[numPoints - (2 * (i))] * pSf[2 * i + numPoints] + */
            /*     pY[numPoints - (2 * (i)) + 1] * pSf[2 * i + numPoints + 1];
             */
            /* temp1Imag = pY[numPoints - (2 * (i))] * pSf[2 * i + numPoints +
             * 1] - */
            /*             pY[numPoints - (2 * (i)) + 1] * pSf[2 * i +
             * numPoints]; */
            temp1Real = ((var1Real * pSf[(2U * numPoints) - (2U * i) - 2U]) +
                         (var1Imag * pSf[(2U * numPoints) - (2U * i) - 2U + 1U]));
            temp1Imag = ((var1Real * pSf[(2U * numPoints) - (2U * i) - 2U + 1U]) -
                         (var1Imag * pSf[(2U * numPoints) - (2U * i) - 2U]));
         }

         /* printf ("psFReal = %0.2f, psFImag = %0.2f\n", */
         /*         pSf[2 * numPoints - 2 * i - 2], */
         /*         pSf[2 * numPoints - 2 * i - 2 + 1]); */

         /* printf ("temp1Real = %0.2f, temp1Imag = %0.2f\n", temp1Real, */
         /*         temp1Imag); */

         /* printf ("temp3Real = %0.2f, temp3Imag = %0.2f\n", temp3Real, */
         /*         temp3Imag); */

         pY[2U * i]                             = temp0Real + temp1Real;
         pY[(2U * i) + 1U]                      = temp0Imag + temp1Imag;
         pY[(numPoints * 2U) - (2U * (i))]      = pY[2U * i];
         pY[(numPoints * 2U) - (2U * (i)) + 1U] = pY[(2U * i) + 1U] * (-1.0f);
      }

      /* printf ("pY natC below:\n"); */
      /* for (i = 0; i < 2 * numPoints; i += 2) { */
      /*    printf ("%d: %.2f, %.2f\n", i >> 1, pY[i], pY[i + 1]); */
      /* } */

      return (status);
   }
}
