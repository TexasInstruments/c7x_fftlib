// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "../../../common/c71/FFTLIB_debug.h"
#include "../FFTLIB_fft1dBatched_i32f_c32fc_o32fc_priv.h"
#include "FFTLIB_types.h"
/* #include "ti_he_impl/targ_defs.h" */

#define SE_PARAM_BASE (0x0000)
#define SE0_PARAM_OFFSET (SE_PARAM_BASE)
#define SE1_PARAM_OFFSET (SE0_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_PARAM_OFFSET (SE1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA1_PARAM_OFFSET (SA0_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA2_PARAM_OFFSET (SA1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA3_PARAM_OFFSET (SA2_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_TAIL_PARAM_OFFSET (SA3_PARAM_OFFSET + SE_PARAM_SIZE)

typedef typename c7x::cfloat_vec CV;
typedef typename c7x::float_vec  V;

/* Split-factor fetch through SE*/
#if defined(_HOST_BUILD)
#define SPLIT_FACTOR_USING_SE 0
#else
#define SPLIT_FACTOR_USING_SE 1
#endif

FFTLIB_STATUS
FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_ci(FFTLIB_kernelHandle                                  handle,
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
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerInitArgs->numPoints;
   uint32_t numChannels = pKerInitArgs->numChannels;
   uint8_t  outmode     = pKerInitArgs->outmode;

   __SE_TEMPLATE_v1 se0_param     = __gen_SE_TEMPLATE_v1();
   __SE_TEMPLATE_v1 se1_param     = __gen_SE_TEMPLATE_v1();
   __SE_TEMPLATE_v1 se_param_tail = __gen_SE_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa1_param = __gen_SA_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa2_param = __gen_SA_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa3_param = __gen_SA_TEMPLATE_v1();

   FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_InitArgs fftInitArgs;
   fftInitArgs.funcStyle   = FFTLIB_FUNCTION_OPTIMIZED;
   fftInitArgs.numPoints   = numPoints >> 1;
   fftInitArgs.numChannels = numChannels;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_init((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, bufParamsX,
                                                       bufParamsW, bufParamsXFFT, &fftInitArgs);

   uint32_t numPointsOut = (outmode == 1) ? numPoints : (numPoints >> 1) + 1;
   uint32_t elementCount = c7x::element_count_of<CV>::value;

   uint32_t numElem    = (numPoints >> 1) - 1U;
   uint32_t fullBlocks = (numPoints >> 1) / elementCount;
   uint32_t SEBlocks   = ((fullBlocks > 0U) ? fullBlocks : 1U);

#if SPLIT_FACTOR_USING_SE
   /* element type is 64 bits, element count reflects type */
   se0_param.ICNT0 = elementCount;
   se0_param.DIM1  = 0; /* set in exec from the pSf - pXFFT offset */
   se0_param.ICNT1 = 2;
   se0_param.DIM2  = elementCount;
   se0_param.ICNT2 = SEBlocks;

   se0_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se0_param.VECLEN                                                = c7x::se_veclen<CV>::value;
   se0_param.DIMFMT                                                = __SE_DIMFMT_3D;
   se0_param.DECDIM1                                               = __SE_DECDIM_DIM2;
   se0_param.DECDIM1_WIDTH                                         = (numPoints >> 1) - 1;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET)) = se0_param;

   se1_param.ICNT0 = elementCount;
   se1_param.DIM1  = 0; /* set in exec from the pSf - pXFFT offset */
   se1_param.ICNT1 = 2;
   se1_param.DIM2  = -(int32_t) elementCount;
   se1_param.ICNT2 = SEBlocks;

   se1_param.DIR                                                   = __SE_DIR_DEC;
   se1_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se1_param.VECLEN                                                = c7x::se_veclen<CV>::value;
   se1_param.DIMFMT                                                = __SE_DIMFMT_3D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET)) = se1_param;
#else

   /* element type is 64 bits, element count reflects type */
   se0_param.ICNT0 = elementCount;
   se0_param.DIM1  = elementCount;
   se0_param.ICNT1 = SEBlocks;
   se0_param.DIM2  = (numPoints >> 1);
   se0_param.ICNT2 = numChannels;

   se0_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se0_param.VECLEN                                                = c7x::se_veclen<CV>::value;
   se0_param.DIMFMT                                                = __SE_DIMFMT_3D;
   se0_param.DECDIM1                                               = __SE_DECDIM_DIM1;
   se0_param.DECDIM1_WIDTH                                         = (numPoints >> 1) - 1;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET)) = se0_param;

   se1_param.ICNT0 = SEBlocks * elementCount;
   se1_param.DIM1  = (numPoints >> 1);
   se1_param.ICNT1 = numChannels;

   se1_param.DIR                                                   = __SE_DIR_DEC;
   se1_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se1_param.VECLEN                                                = c7x::se_veclen<CV>::value;
   se1_param.DIMFMT                                                = __SE_DIMFMT_2D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET)) = se1_param;

   /* Split Factor fetch forward */
   sa2_param.ICNT0 = elementCount;
   sa2_param.DIM1  = elementCount;
   sa2_param.ICNT1 = SEBlocks;
   sa2_param.DIM2  = 0;
   sa2_param.ICNT2 = numChannels;

   sa2_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
   sa2_param.DIMFMT                                                = __SA_DIMFMT_3D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_PARAM_OFFSET)) = sa2_param;

   /* Split Factor fetch inverse */
   sa3_param.ICNT0 = elementCount;
   sa3_param.DIM1  = -(int32_t) elementCount;
   sa3_param.ICNT1 = SEBlocks;
   sa3_param.DIM2  = 0;
   sa3_param.ICNT2 = numChannels;

   sa3_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
   sa3_param.DIMFMT                                                = __SA_DIMFMT_3D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA3_PARAM_OFFSET)) = sa3_param;
#endif

   sa0_param.ICNT0                                                 = SEBlocks * elementCount;
   sa0_param.DIM1                                                  = (numPointsOut);
   sa0_param.ICNT1                                                 = numChannels;
   sa0_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
   sa0_param.DIMFMT                                                = __SA_DIMFMT_2D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET)) = sa0_param;

   uint32_t rem = (numElem > (fullBlocks * elementCount)) ? (numElem - (fullBlocks * elementCount)) : 0U;

   pKerPrivArgs->SEBlocks     = fullBlocks;
   pKerPrivArgs->numPointsOut = numPointsOut;
   pKerPrivArgs->rem          = rem;
   pKerPrivArgs->baseBin      = 1U + (fullBlocks * elementCount);

   if (rem > 0U) {
      se_param_tail.ICNT0                                                 = rem;
      se_param_tail.ICNT1                                                 = numChannels;
      se_param_tail.DIM1                                                  = (numPoints >> 1);
      se_param_tail.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se_param_tail.VECLEN                                                = c7x::se_veclen<CV>::value;
      se_param_tail.DIMFMT                                                = __SE_DIMFMT_2D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TAIL_PARAM_OFFSET)) = se_param_tail;
   }

   /* only need to store complex conjugate if full spectrum */
   if (outmode == 1) {
      sa1_param.ICNT0                                                 = elementCount;
      sa1_param.DIM1                                                  = -(int32_t) elementCount;
      sa1_param.ICNT1                                                 = SEBlocks;
      sa1_param.DIM2                                                  = (numPoints);
      sa1_param.ICNT2                                                 = numChannels;
      sa1_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
      sa1_param.DIMFMT                                                = __SA_DIMFMT_3D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_PARAM_OFFSET)) = sa1_param;
   }

   else {
      /* Nothing for half spectrum */
   }

   return (status);
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                               FFTLIB_F32 *restrict pX,
                                                                               FFTLIB_F32 *restrict pW,
                                                                               FFTLIB_F32 *restrict pXFFT,
                                                                               FFTLIB_F32 *restrict pSf,
                                                                               FFTLIB_F32 *restrict pY)
{

   FFTLIB_STATUS                                  status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   __SE_TEMPLATE_v1 se0Params; // SE parameter vector
   __SE_TEMPLATE_v1 se1Params; // SE parameter vector

   /* __SE_TEMPLATE_v1 se1ParamsLast = __gen_SE_TEMPLATE_v1 (); */
   __SA_TEMPLATE_v1 sa0Params;

   se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET);
   se1Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET);
   sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET);

   uint32_t elementCount = c7x::element_count_of<CV>::value;
   uint32_t SEBlocks     = pKerPrivArgs->SEBlocks;

   __vpred tmp;
   CV     *addr;

   FFTLIB_F32 *restrict pYLocal  = pY;

   __SA0_OPEN(sa0Params);

   CV var0, var1;
   CV temp0, temp1;
   CV sFA, sFB;
   CV regStore0, regStore1;

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   uint32_t i  = 0;
   uint32_t ch = 0;

   /* Full Spectrum Outmode */

   /* full spectrum complex conjugate store */
   __SA_TEMPLATE_v1 sa1Params;
   sa1Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_PARAM_OFFSET);
   __SA1_OPEN(sa1Params);

   FFTLIB_F32 *restrict pYLocalReverse = pYLocal + (2 * numPoints - (elementCount << 1));

   /* FFTLIB_asm(" MARK 8"); */
#if SPLIT_FACTOR_USING_SE
   uint32_t sfOffset = (((uint64_t) pSf - (uint64_t) pXFFT)) / sizeof(cfloat);
   se0Params.DIM1    = sfOffset;
   se1Params.DIM1    = sfOffset + (numPoints >> 1) - 1;

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (ch = 0; ch < numChannels; ch++) {
      __SE0_OPEN(pXFFT + ch * numPoints + 2, se0Params);
      __SE1_OPEN(pXFFT + ch * numPoints + numPoints, se1Params);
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
         addr = c7x::strm_agen<1, CV>::get_adv(pYLocalReverse);

         __vstore_pred(tmp, addr, (__reverse(regStore1)));

         tmp       = c7x::strm_agen<0, CV>::get_vpred();
         addr      = c7x::strm_agen<0, CV>::get_adv(pYLocal + 2);

         __vstore_pred(tmp, addr, regStore0);
      }
      /*********************************/
      /* Write pY[0] and pY[numPoints] */
      /*********************************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c = numPoints * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[c + 0] = temp2 + temp3;

      // pY[numPoints]
      pY[(c << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(c << 1) + numPoints + 1] = 0;

      se0Params.DIM1 = se0Params.DIM1 - (numPoints>>1);
      se1Params.DIM1 = se1Params.DIM1 - (numPoints>>1);

      __SE0_CLOSE();
      __SE1_CLOSE();
   }
#else
   __SA_TEMPLATE_v1 sa2Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_PARAM_OFFSET);
   __SA_TEMPLATE_v1 sa3Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA3_PARAM_OFFSET);
   FFTLIB_F32 *restrict pSfLocal = pSf;
   CV                  *addrSf;
   __vpred              tmpSf;

   __SE0_OPEN(pXFFT + 2, se0Params);
   __SE1_OPEN(pXFFT + numPoints, se1Params);
   __SA2_OPEN(sa2Params);
   __SA3_OPEN(sa3Params);

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (ch = 0; ch < numChannels; ch++) {
      for (i = 0; i < SEBlocks; i++) {
         var0 = c7x::strm_eng<0, CV>::get_adv();
         var1 = c7x::strm_eng<1, CV>::get_adv();

         tmpSf  = c7x::strm_agen<2, CV>::get_vpred();
         addrSf = c7x::strm_agen<2, CV>::get_adv(pSfLocal + 2);
         sFA    = __vload_pred(tmpSf, addrSf);

         tmpSf  = c7x::strm_agen<3, CV>::get_vpred();
         addrSf = c7x::strm_agen<3, CV>::get_adv(pSf + (numPoints * 2) - (elementCount * 2) - 2);
         sFB    = __reverse(__vload_pred(tmpSf, addrSf));
         temp0 = (__complex_multiply(var0, c7x::as_cfloat_vec(sFA)));
         temp1 = (__complex_conjugate_multiply(var1, c7x::as_cfloat_vec(sFB)));

         regStore0 = temp0 + temp1;
         regStore1 = c7x::as_cfloat_vec((c7x::as_ulong_vec(regStore0)) ^ (xorVec));

         tmp  = c7x::strm_agen<1, CV>::get_vpred();
         addr = c7x::strm_agen<1, CV>::get_adv(pYLocalReverse);

         __vstore_pred(tmp, addr, (__reverse(regStore1)));

         tmp       = c7x::strm_agen<0, CV>::get_vpred();
         addr      = c7x::strm_agen<0, CV>::get_adv(pYLocal + 2);

         __vstore_pred(tmp, addr, regStore0);
      }
      /*********************************/
      /* Write pY[0] and pY[numPoints] */
      /*********************************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c = numPoints * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[c + 0] = temp2 + temp3;

      // pY[numPoints]
      pY[(c << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(c << 1) + numPoints + 1] = 0;
   }
   __SE0_CLOSE();
   __SE1_CLOSE();
   __SA2_CLOSE();
   __SA3_CLOSE();
#endif
   /* FFTLIB_asm(" MARK 9"); */

   __SA1_CLOSE();

   __SA0_CLOSE();

   return status;
}

static inline void FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_rem_ci(FFTLIB_kernelHandle handle,
                                                                           FFTLIB_F32 *restrict pXFFT,
                                                                           FFTLIB_F32 *restrict pSf,
                                                                           FFTLIB_F32 *restrict pY)
{
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   __SE_TEMPLATE_v1 se0Params;

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   uint32_t elementCount = c7x::element_count_of<CV>::value;
   uint32_t rem          = pKerPrivArgs->rem;
   uint32_t baseBin      = pKerPrivArgs->baseBin;
   uint32_t ch           = 0;

   __vpred predForw = __mask_long(rem);
   __vpred predRev  = __and(__mask_long(elementCount), __negate(__mask_long(elementCount - rem)));

   CV sfVec0 = __vload_pred(predForw, (CV *) (pSf + 2U * baseBin));
   CV sfVec1 = __reverse(__vload_pred(predRev, (CV *) (pSf + 2 * ((int32_t) numPoints - (int32_t) elementCount - (int32_t) baseBin))));

   se0Params     = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TAIL_PARAM_OFFSET);
   __SE0_OPEN(pXFFT + 2U * baseBin, se0Params);
   se0Params.DIR = __SE_DIR_DEC;
   __SE1_OPEN(pXFFT + 2U * (rem + 1U), se0Params);

   for (ch = 0; ch < numChannels; ch++) {
      uint32_t offset = numPoints * ch;

      CV inVec0 = c7x::strm_eng<0, CV>::get_adv();
      CV inVec1 = c7x::strm_eng<1, CV>::get_adv();

      CV out0 = __complex_multiply(inVec0, c7x::as_cfloat_vec(sfVec0)) +
                __complex_conjugate_multiply(inVec1, c7x::as_cfloat_vec(sfVec1));

      __vstore_pred(predForw, (CV *) (pY + 2U * (offset + baseBin)), out0);

      CV out1 = c7x::as_cfloat_vec((c7x::as_ulong_vec(out0)) ^ (xorVec));
      __vstore_pred(predRev, (CV *) (pY + 2 * ((int32_t) offset + (int32_t) numPoints - (int32_t) baseBin - (int32_t) elementCount + 1)), __reverse(out1));
   }
   __SE0_CLOSE();
   __SE1_CLOSE();
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_nonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                                  FFTLIB_F32 *restrict pX,
                                                                                  FFTLIB_F32 *restrict pW,
                                                                                  FFTLIB_F32 *restrict pXFFT,
                                                                                  FFTLIB_F32 *restrict pSf,
                                                                                  FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   status = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci(handle, pX, pW, pXFFT, pSf, pY);

   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_rem_ci(handle, pXFFT, pSf, pY);

   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_small_exec_ci(FFTLIB_kernelHandle handle,
                                                                              FFTLIB_F32 *restrict pX,
                                                                              FFTLIB_F32 *restrict pW,
                                                                              FFTLIB_F32 *restrict pXFFT,
                                                                              FFTLIB_F32 *restrict pSf,
                                                                              FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                                  status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;
   uint32_t ch          = 0;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_rem_ci(handle, pXFFT, pSf, pY);

   for (ch = 0; ch < numChannels; ch++) {
      /*********************************/
      /* Write pY[0] and pY[numPoints] */
      /*********************************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c = numPoints * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[c + 0] = temp2 + temp3;

      // pY[numPoints]
      pY[(c << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(c << 1) + numPoints + 1] = 0;
   }

   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                               FFTLIB_F32 *restrict pX,
                                                                               FFTLIB_F32 *restrict pW,
                                                                               FFTLIB_F32 *restrict pXFFT,
                                                                               FFTLIB_F32 *restrict pSf,
                                                                               FFTLIB_F32 *restrict pY)
{

   FFTLIB_STATUS                                  status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   __SE_TEMPLATE_v1 se0Params; // SE parameter vector
   __SE_TEMPLATE_v1 se1Params; // SE parameter vector

   /* __SE_TEMPLATE_v1 se1ParamsLast = __gen_SE_TEMPLATE_v1 (); */
   __SA_TEMPLATE_v1 sa0Params;

   se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET);
   se1Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET);
   sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET);

   uint32_t SEBlocks     = pKerPrivArgs->SEBlocks;
   uint32_t numPointsOut = pKerPrivArgs->numPointsOut;

   __vpred tmp;
   CV     *addr;

   FFTLIB_F32 *restrict pYLocal  = pY;

   __SA0_OPEN(sa0Params);

   CV var0, var1;
   CV temp0, temp1;
   CV sFA, sFB;
   CV regStore0;

   uint32_t i  = 0;
   uint32_t ch = 0;

   /* Half Spectrum Outmode */

   /* FFTLIB_asm(" MARK 8"); */
#if SPLIT_FACTOR_USING_SE
   uint32_t sfOffset = (((uint64_t) pSf - (uint64_t) pXFFT)) / sizeof(cfloat);
   se0Params.DIM1    = sfOffset;
   se1Params.DIM1    = sfOffset + (numPoints >> 1) - 1;

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (ch = 0; ch < numChannels; ch++) {
      __SE0_OPEN(pXFFT + ch * numPoints + 2, se0Params);
      __SE1_OPEN(pXFFT + ch * numPoints + numPoints, se1Params);
      for (i = 0; i < SEBlocks; i++) {
         var0 = c7x::strm_eng<0, CV>::get_adv();
         var1 = c7x::strm_eng<1, CV>::get_adv();

         sFA = c7x::strm_eng<0, CV>::get_adv();
         sFB = c7x::strm_eng<1, CV>::get_adv();

         temp0 = (__complex_multiply(var0, c7x::as_cfloat_vec(sFA)));
         temp1 = (__complex_conjugate_multiply(var1, c7x::as_cfloat_vec(sFB)));

         regStore0 = temp0 + temp1;
         tmp       = c7x::strm_agen<0, CV>::get_vpred();
         addr      = c7x::strm_agen<0, CV>::get_adv(pYLocal + 2);

         __vstore_pred(tmp, addr, regStore0);
      }

      /***************/
      /* Write pY[0] */
      /***************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c    = numPoints * ch;
      uint32_t cout = numPointsOut * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[cout + 0] = temp2 + temp3;

      /***************/
      /* Write pY[N] */
      /***************/

      pY[(cout << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(cout << 1) + numPoints + 1] = 0;

      se0Params.DIM1 = se0Params.DIM1 -(numPoints>>1);
      se1Params.DIM1 = se1Params.DIM1 -(numPoints>>1);

      __SE0_CLOSE();
      __SE1_CLOSE();
   }
#else
   __SA_TEMPLATE_v1 sa2Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_PARAM_OFFSET);
   __SA_TEMPLATE_v1 sa3Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA3_PARAM_OFFSET);
   FFTLIB_F32 *restrict pSfLocal = pSf;
   CV                  *addrSf;
   __vpred              tmpSf;
   uint32_t             elementCount = c7x::element_count_of<CV>::value;

   __SE0_OPEN(pXFFT + 2, se0Params);
   __SE1_OPEN(pXFFT + numPoints, se1Params);
   __SA2_OPEN(sa2Params);
   __SA3_OPEN(sa3Params);

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (ch = 0; ch < numChannels; ch++) {
      for (i = 0; i < SEBlocks; i++) {
         var0 = c7x::strm_eng<0, CV>::get_adv();
         var1 = c7x::strm_eng<1, CV>::get_adv();

         tmpSf  = c7x::strm_agen<2, CV>::get_vpred();
         addrSf = c7x::strm_agen<2, CV>::get_adv(pSfLocal + 2);
         sFA    = __vload_pred(tmpSf, addrSf);

         tmpSf  = c7x::strm_agen<3, CV>::get_vpred();
         addrSf = c7x::strm_agen<3, CV>::get_adv(pSf + (numPoints * 2) - (elementCount * 2) - 2);
         sFB    = __reverse(__vload_pred(tmpSf, addrSf));

         temp0 = (__complex_multiply(var0, c7x::as_cfloat_vec(sFA)));
         temp1 = (__complex_conjugate_multiply(var1, c7x::as_cfloat_vec(sFB)));

         regStore0 = temp0 + temp1;
         tmp       = c7x::strm_agen<0, CV>::get_vpred();
         addr      = c7x::strm_agen<0, CV>::get_adv(pYLocal + 2);

         __vstore_pred(tmp, addr, regStore0);
      }

      /***************/
      /* Write pY[0] */
      /***************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c    = numPoints * ch;
      uint32_t cout = numPointsOut * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[cout + 0] = temp2 + temp3;

      /***************/
      /* Write pY[N] */
      /***************/

      pY[(cout << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(cout << 1) + numPoints + 1] = 0;
   }
   __SE0_CLOSE();
   __SE1_CLOSE();
   __SA2_CLOSE();
   __SA3_CLOSE();
#endif

   /* FFTLIB_asm(" MARK 9"); */

   __SA0_CLOSE();

   return status;
}

static inline void FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_rem_ci(FFTLIB_kernelHandle handle,
                                                                           FFTLIB_F32 *restrict pXFFT,
                                                                           FFTLIB_F32 *restrict pSf,
                                                                           FFTLIB_F32 *restrict pY)
{
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   __SE_TEMPLATE_v1 se0Params;

   uint32_t elementCount = c7x::element_count_of<CV>::value;
   uint32_t numPointsOut = pKerPrivArgs->numPointsOut;
   uint32_t rem          = pKerPrivArgs->rem;
   uint32_t baseBin      = pKerPrivArgs->baseBin;
   uint32_t ch           = 0;

   __vpred predForw = __mask_long(rem);
   __vpred predRev  = __and(__mask_long(elementCount), __negate(__mask_long(elementCount - rem)));

   CV sfVec0 = __vload_pred(predForw, (CV *) (pSf + 2U * baseBin));
   CV sfVec1 = __reverse(__vload_pred(predRev, (CV *) (pSf + 2 * ((int32_t) numPoints - (int32_t) elementCount - (int32_t) baseBin))));

   se0Params     = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TAIL_PARAM_OFFSET);
   __SE0_OPEN(pXFFT + 2U * baseBin, se0Params);
   se0Params.DIR = __SE_DIR_DEC;
   __SE1_OPEN(pXFFT + 2U * (rem + 1U), se0Params);

   for (ch = 0; ch < numChannels; ch++) {
      uint32_t offset = numPointsOut * ch;

      CV inVec0 = c7x::strm_eng<0, CV>::get_adv();
      CV inVec1 = c7x::strm_eng<1, CV>::get_adv();

      CV out0 = __complex_multiply(inVec0, c7x::as_cfloat_vec(sfVec0)) +
                __complex_conjugate_multiply(inVec1, c7x::as_cfloat_vec(sfVec1));

      __vstore_pred(predForw, (CV *) (pY + 2U * (offset + baseBin)), out0);
   }
   __SE0_CLOSE();
   __SE1_CLOSE();
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_nonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                                  FFTLIB_F32 *restrict pX,
                                                                                  FFTLIB_F32 *restrict pW,
                                                                                  FFTLIB_F32 *restrict pXFFT,
                                                                                  FFTLIB_F32 *restrict pSf,
                                                                                  FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   status = FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci(handle, pX, pW, pXFFT, pSf, pY);

   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_rem_ci(handle, pXFFT, pSf, pY);

   return status;
}

FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_small_exec_ci(FFTLIB_kernelHandle handle,
                                                                              FFTLIB_F32 *restrict pX,
                                                                              FFTLIB_F32 *restrict pW,
                                                                              FFTLIB_F32 *restrict pXFFT,
                                                                              FFTLIB_F32 *restrict pSf,
                                                                              FFTLIB_F32 *restrict pY)
{
   FFTLIB_STATUS                                  status = FFTLIB_SUCCESS;
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs *) handle;
   uint32_t numPoints    = pKerPrivArgs->numPoints;
   uint32_t numChannels  = pKerPrivArgs->numChannels;
   uint32_t numPointsOut = pKerPrivArgs->numPointsOut;
   uint32_t ch           = 0;

   status = FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pX, pW, pXFFT);

   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_rem_ci(handle, pXFFT, pSf, pY);

   for (ch = 0; ch < numChannels; ch++) {
      /***************/
      /* Write pY[0] */
      /***************/

      cfloat var2, temp2, temp3;
      /* current channel row */
      uint32_t c    = numPoints * ch;
      uint32_t cout = numPointsOut * ch;

      // pY[0]
      var2 = ((cfloat *) pXFFT)[(c >> 1) + 0];

      temp2 = __complex_multiply(var2, (((cfloat *) pSf)[0]));
      temp3 = __complex_conjugate_multiply(var2, (((cfloat *) pSf)[numPoints - 1]));

      ((cfloat *) pY)[cout + 0] = temp2 + temp3;

      /***************/
      /* Write pY[N] */
      /***************/

      pY[(cout << 1) + numPoints]     = pXFFT[c + 0] - pXFFT[c + 1];
      pY[(cout << 1) + numPoints + 1] = 0;
   }

   return status;
}
