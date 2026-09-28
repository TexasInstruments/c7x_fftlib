// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "../../../common/c71/FFTLIB_debug.h"
#include "../FFTLIB_fft1d_i32f_c32fc_o32fc_priv.h"

#define SE_PARAM_BASE (0x0000)
#define SE0_PARAM_OFFSET (SE_PARAM_BASE)
#define SE1_PARAM_OFFSET (SE0_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE1_PARAM_OFFSET_LAST (SE1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_PARAM_OFFSET (SE1_PARAM_OFFSET_LAST + SE_PARAM_SIZE)
#define SA1_PARAM_OFFSET (SA0_PARAM_OFFSET + SE_PARAM_SIZE)

typedef typename c7x::cfloat_vec CV;
typedef typename c7x::float_vec  V;

FFTLIB_STATUS FFTLIB_fft1d_i32f_c32fc_o32fc_init_ci(FFTLIB_kernelHandle                           handle,
                                                    const FFTLIB_bufParams1D_t                   *bufParamsX,
                                                    const FFTLIB_bufParams1D_t                   *bufParamsW,
                                                    const FFTLIB_bufParams1D_t                   *bufParamsXFFT,
                                                    const FFTLIB_bufParams1D_t                   *bufParamsSf,
                                                    const FFTLIB_bufParams1D_t                   *bufParamsY,
                                                    const FFTLIB_fft1d_i32f_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS                           status       = FFTLIB_SUCCESS;
   FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                *pBlock       = pKerPrivArgs->bufPblock;

   {

      uint32_t         numPoints;
      __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
      __SE_TEMPLATE_v1 se1_param = __gen_SE_TEMPLATE_v1();
      __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();
      __SA_TEMPLATE_v1 sa1_param = __gen_SA_TEMPLATE_v1();

      // se1 params for last loop
      __SE_TEMPLATE_v1 se1_param_last = __gen_SE_TEMPLATE_v1();
      numPoints = bufParamsX->dim_x;

      FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_InitArgs fftInitArgs;
      fftInitArgs.funcStyle   = FFTLIB_FUNCTION_OPTIMIZED;
      fftInitArgs.numPoints   = numPoints >> 1;
      fftInitArgs.numChannels = 1;

      status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_init((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, bufParamsX,
                                                          bufParamsW, bufParamsXFFT, &fftInitArgs);

      uint32_t elementCount = c7x::element_count_of<CV>::value;
      uint32_t halfPoints   = numPoints >> 1;
      uint32_t fullBlocks   = halfPoints / elementCount;
      uint32_t SEBlocks     = (fullBlocks > 0U) ? fullBlocks : 1U;

      pKerPrivArgs->halfPoints = halfPoints;
      pKerPrivArgs->SEBlocks   = fullBlocks;
      pKerPrivArgs->rem        = halfPoints % elementCount;
      pKerPrivArgs->baseBin    = fullBlocks * elementCount;

      se0_param.ICNT0 = elementCount;
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = 0; /* set in exec from the pSf - pXFFT offset */
      se0_param.ICNT2 = SEBlocks;
      se0_param.DIM2  = elementCount;

      se0_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.VECLEN                                                = c7x::se_veclen<CV>::value;
      se0_param.DIMFMT                                                = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET)) = se0_param;

      se1_param.ICNT0 = elementCount;
      se1_param.ICNT1 = 2;
      se1_param.DIM1  = 0; /* set in exec from the pSf - pXFFT offset */
      se1_param.ICNT2 = SEBlocks;
      se1_param.DIM2  = -(int32_t) elementCount;

      se1_param.DIR                                                   = __SE_DIR_DEC;
      se1_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se1_param.VECLEN                                                = c7x::se_veclen<CV>::value;
      se1_param.DIMFMT                                                = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET)) = se1_param;

      /* sa0_param = (0); */
      sa0_param.ICNT0                                                 = numPoints >> 1;
      sa0_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
      sa0_param.DIMFMT                                                = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET)) = sa0_param;

      se1_param_last.ICNT0                                                 = numPoints >> 1;
      se1_param_last.DIR                                                   = __SE_DIR_DEC;
      se1_param_last.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
      se1_param_last.VECLEN                                                = c7x::se_veclen<CV>::value;
      se1_param_last.DIMFMT                                                = __SE_DIMFMT_1D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET_LAST)) = se1_param_last;

      sa1_param.ICNT0                                                 = elementCount;
      sa1_param.ICNT1                                                 = SEBlocks;
      sa1_param.DIM1                                                  = -(int32_t) elementCount;
      sa1_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
      sa1_param.DIMFMT                                                = __SA_DIMFMT_2D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_PARAM_OFFSET)) = sa1_param;
   }
   return (status);
}

FFTLIB_STATUS FFTLIB_fft1d_i32f_c32fc_o32fc_powOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                           FFTLIB_F32 *restrict pX,
                                                           FFTLIB_F32 *restrict pW,
                                                           FFTLIB_F32 *restrict pXFFT,
                                                           FFTLIB_F32 *restrict pSf,
                                                           FFTLIB_F32 *restrict pY)
{

   FFTLIB_STATUS                           status       = FFTLIB_SUCCESS;
   FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                *pBlock       = pKerPrivArgs->bufPblock;

   uint32_t numPoints;

   numPoints = pKerPrivArgs->numPoints;

   /* typedef typename c7x::cfloat_vec CV; */
   /* typedef typename c7x::float_vec  V; */

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   __SE_TEMPLATE_v1 se0Params; // SE parameter vector
   __SE_TEMPLATE_v1 se1Params; // SE parameter vector

   __SA_TEMPLATE_v1 sa0Params;
   __SA_TEMPLATE_v1 sa1Params;

   se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET);
   se1Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET);
   sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET);
   sa1Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_PARAM_OFFSET);

   uint32_t offset = (((uint64_t) pSf - (uint64_t) pXFFT)) / sizeof(cfloat);
   se0Params.DIM1  = offset;
   se1Params.DIM1  = offset + (numPoints >> 1) - 1;

   CV var0, var1;
   CV temp0, temp1;
   CV sFA, sFB;
   CV regStore0, regStore1;

   __vpred tmp;
   CV     *addr;

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   uint32_t i            = 0;
   uint32_t elementCount = c7x::element_count_of<CV>::value;
   uint32_t SEBlocks     = pKerPrivArgs->SEBlocks;

   /* printf ("\npXFFT Opt below:\n\n"); */
   /* for (i = 0; i < numPoints; i++) { */
   /*    printf ("%.2f, ", pXFFT[i]); */
   /* } */
   /* printf ("\n\n"); */

   /* printf ("\npXFFT:%p, pSf:%p, pSf- pXFFT:%d\n", pXFFT, pSf, */
   /*         ((uint64_t) pSf - (uint64_t) pXFFT)); */

   __SE0_OPEN(&(pXFFT[0]), se0Params);
   __SE1_OPEN(&(pXFFT[numPoints + 2]), se1Params);
   __SA0_OPEN(sa0Params);
   __SA1_OPEN(sa1Params);

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (i = 0; i < SEBlocks; i++) {
      var0 = c7x::strm_eng<0, CV>::get_adv();
      var1 = c7x::strm_eng<1, CV>::get_adv();

      sFA = c7x::strm_eng<0, CV>::get_adv();
      sFB = c7x::strm_eng<1, CV>::get_adv();

      temp0 = (__complex_multiply(var0, c7x::as_cfloat_vec(sFA)));
      temp1 = (__complex_conjugate_multiply(var1, c7x::as_cfloat_vec(sFB)));

      regStore0 = temp0 + temp1;
      regStore1 = c7x::as_cfloat_vec((c7x::as_ulong_vec(regStore0)) ^ (xorVec));

      tmp  = c7x::strm_agen<1, CV>::get_vpred();
      addr = c7x::strm_agen<1, CV>::get_adv(&pY[2 * numPoints + 2 - (elementCount << 1)]);
      __vstore_pred(tmp, addr, (__reverse(regStore1)));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(&pY[0]);
      __vstore_pred(tmp, addr, regStore0);
   }

   __SA0_CLOSE();
   __SA1_CLOSE();
   /* __SA2_CLOSE (); */
   __SE0_CLOSE();
   __SE1_CLOSE();

   /* __SE1_OPEN (&(pY[numPoints]), se1ParamsLast); */
   /* __SA0_OPEN (sa0Params); */

   /* FFTLIB_asm (" MARK 10"); */
   /* FFTLIB_UNROLL (2) */
   /* for (i = 0; i < (numPoints >> 1) / (elementCount); i++) { */
   /*    var1 = c7x::strm_eng<1, CV>::get_adv (); */
   /*    var1 = c7x::as_cfloat_vec ((c7x::as_ulong_vec (var1)) ^ (xorVec)); */

   /*    tmp  = c7x::strm_agen<0, V>::get_vpred (); */
   /*    addr = c7x::strm_agen<0, V>::get_adv (&pY[2 + numPoints]); */

   /*    __vstore_pred (tmp, addr, c7x::as_float_vec (var1)); */
   /* } */
   /* FFTLIB_asm (" MARK 11"); */

   /* __SE1_CLOSE (); */
   /* __SA0_CLOSE (); */

   /*********************************/
   /* Write pY[0] and pY[numPoints] */
   /*********************************/

   cfloat var2, temp2, temp3;

   // pY[0]
   var2 = ((cfloat *) pXFFT)[0];

   temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
   temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

   ((cfloat *) pY)[0] = temp2 + temp3;
   /* printf ("%.2f, %.2f\n", var2.r (), var2.i ()); */

   // pY[numPoints]
   pY[numPoints]     = pXFFT[0] - pXFFT[1];
   pY[numPoints + 1] = 0;

   /* printf ("pY Opt below:\n"); */
   /* for (i = 0; i < 2 * numPoints; i += 2) { */
   /*    printf ("%d: %.2f, %.2f\n", i >> 1, pY[i], pY[i + 1]); */
   /* } */
   /* printf ("\n\n"); */

   return status;
}

static inline void FFTLIB_fft1d_i32f_c32fc_o32fc_rem_ci(FFTLIB_kernelHandle handle,
                                                        FFTLIB_F32 *restrict pXFFT,
                                                        FFTLIB_F32 *restrict pSf,
                                                        FFTLIB_F32 *restrict pY)
{
   FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *) handle;

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   uint32_t elementCount = c7x::element_count_of<CV>::value;
   uint32_t halfPoints   = pKerPrivArgs->halfPoints;
   uint32_t rem          = pKerPrivArgs->rem;
   uint32_t baseBin      = pKerPrivArgs->baseBin;

   int32_t shift    = (int32_t) rem - (int32_t) elementCount;
   __vpred predForw = __mask_long(rem);
   __vpred predRev  = __and(__mask_long(elementCount), __negate(__mask_long(elementCount - rem)));

   CV inVec0 = __vload_pred(predForw, (CV *) (pXFFT + 2U * baseBin));
   CV sfVec0 = __vload_pred(predForw, (CV *) (pSf + 2U * baseBin));
   CV inVec1 = __reverse(__vload_pred(predRev, (CV *) (pXFFT + 2 * (shift + 1))));
   CV sfVec1 = __reverse(__vload_pred(predRev, (CV *) (pSf + 2 * ((int32_t) halfPoints + shift))));

   CV out0 = __complex_multiply(inVec0, c7x::as_cfloat_vec(sfVec0)) +
             __complex_conjugate_multiply(inVec1, c7x::as_cfloat_vec(sfVec1));

   __vstore_pred(predForw, (CV *) (pY + 2U * baseBin), out0);

   CV out1 = c7x::as_cfloat_vec((c7x::as_ulong_vec(out0)) ^ (xorVec));
   __vstore_pred(predRev, (CV *) (pY + 2 * ((int32_t) halfPoints + shift + 1)), __reverse(out1));
}

FFTLIB_STATUS FFTLIB_fft1d_i32f_c32fc_o32fc_nonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32 *restrict pX,
                                                              FFTLIB_F32 *restrict pW,
                                                              FFTLIB_F32 *restrict pXFFT,
                                                              FFTLIB_F32 *restrict pSf,
                                                              FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                           status       = FFTLIB_SUCCESS;

   status = FFTLIB_fft1d_i32f_c32fc_o32fc_powOf2_exec_ci(handle, pX, pW, pXFFT, pSf, pY);

   FFTLIB_fft1d_i32f_c32fc_o32fc_rem_ci(handle, pXFFT, pSf, pY);

   return status;
}

FFTLIB_STATUS FFTLIB_fft1d_i32f_c32fc_o32fc_small_exec_ci(FFTLIB_kernelHandle handle,
                                                          FFTLIB_F32 *restrict pX,
                                                          FFTLIB_F32 *restrict pW,
                                                          FFTLIB_F32 *restrict pXFFT,
                                                          FFTLIB_F32 *restrict pSf,
                                                          FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                           status       = FFTLIB_SUCCESS;
   FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_fft1d_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint32_t                                numPoints    = pKerPrivArgs->numPoints;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   FFTLIB_fft1d_i32f_c32fc_o32fc_rem_ci(handle, pXFFT, pSf, pY);

   /*********************************/
   /* Write pY[0] and pY[numPoints] */
   /*********************************/

   cfloat var2, temp2, temp3;

   // pY[0]
   var2  = ((cfloat *) pXFFT)[0];
   temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
   temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

   ((cfloat *) pY)[0] = temp2 + temp3;

   // pY[numPoints]
   pY[numPoints]     = pXFFT[0] - pXFFT[1];
   pY[numPoints + 1] = 0;

   return status;
}
