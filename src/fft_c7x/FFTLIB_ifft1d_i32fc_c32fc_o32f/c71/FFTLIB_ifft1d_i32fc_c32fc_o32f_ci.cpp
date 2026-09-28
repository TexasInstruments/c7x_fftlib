// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "../../../common/c71/FFTLIB_debug.h"
#include "../FFTLIB_ifft1d_i32fc_c32fc_o32f_priv.h"

#define SE_PARAM_BASE (0x0000)
#define SE0_PARAM_OFFSET (SE_PARAM_BASE)
#define SE1_PARAM_OFFSET (SE0_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE1_PARAM_OFFSET_LAST (SE1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_PARAM_OFFSET (SE1_PARAM_OFFSET_LAST + SE_PARAM_SIZE)
#define SA1_PARAM_OFFSET (SA0_PARAM_OFFSET + SE_PARAM_SIZE)

typedef typename c7x::cfloat_vec CV;
typedef typename c7x::float_vec  V;

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32f_init_ci(FFTLIB_kernelHandle                            handle,
                                                     const FFTLIB_bufParams1D_t                    *bufParamsX,
                                                     const FFTLIB_bufParams1D_t                    *bufParamsW,
                                                     const FFTLIB_bufParams1D_t                    *bufParamsXFFT,
                                                     const FFTLIB_bufParams1D_t                    *bufParamsSf,
                                                     const FFTLIB_bufParams1D_t                    *bufParamsY,
                                                     const FFTLIB_ifft1d_i32fc_c32fc_o32f_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS                            status       = FFTLIB_SUCCESS;
   FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *) handle;
   uint8_t                                 *pBlock       = pKerPrivArgs->bufPblock;

   {

      uint32_t         numPoints;
      __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
      __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();

      numPoints = bufParamsX->dim_x;

      FFTLIB_ifft1d_i32fc_c32fc_o32fc_InitArgs fftInitArgs;
      fftInitArgs.funcStyle = FFTLIB_FUNCTION_OPTIMIZED;

      status = FFTLIB_ifft1d_i32fc_c32fc_o32fc_init((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, bufParamsXFFT,
                                                    bufParamsW, bufParamsY, &fftInitArgs);

      uint32_t elementCount = c7x::element_count_of<CV>::value;
      uint32_t SEBlocks     = ((numPoints >> 1) + elementCount - 1) / elementCount;
      uint32_t offset       = numPoints >> 1;

      se0_param.ICNT0 = elementCount;
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = offset;
      se0_param.ICNT2 = SEBlocks;
      se0_param.DIM2  = elementCount;

      se0_param.ELETYPE                                               = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.VECLEN                                                = c7x::se_veclen<CV>::value;
      se0_param.DIMFMT                                                = __SE_DIMFMT_3D;
      se0_param.DECDIM1                                               = __SE_DECDIM_DIM2;
      se0_param.DECDIM1_WIDTH                                         = offset;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET)) = se0_param;

      sa0_param.ICNT0                                                 = numPoints >> 1;
      sa0_param.VECLEN                                                = c7x::sa_veclen<CV>::value;
      sa0_param.DIMFMT                                                = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET)) = sa0_param;
   }
   return (status);
}

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32f_exec_ci(FFTLIB_kernelHandle handle,
                                                     FFTLIB_F32 *restrict pX,
                                                     FFTLIB_F32 *restrict pW,
                                                     FFTLIB_F32 *restrict pXFFT,
                                                     FFTLIB_F32 *restrict pSf,
                                                     FFTLIB_F32 *restrict pY)
{

   FFTLIB_STATUS                            status       = FFTLIB_SUCCESS;
   FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32f_PrivArgs *) handle;
   uint8_t                                 *pBlock       = pKerPrivArgs->bufPblock;

   uint32_t numPoints;

   numPoints = pKerPrivArgs->numPoints;

   /* typedef typename c7x::cfloat_vec CV; */
   /* typedef typename c7x::float_vec  V; */

   __SE_TEMPLATE_v1 se0Params; // SE parameter vector

   __SA_TEMPLATE_v1 sa0Params;

   se0Params = *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_PARAM_OFFSET);
   sa0Params = *(__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_PARAM_OFFSET);

   /* se1ParamsLast = */
   /*     *(__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_PARAM_OFFSET_LAST); */

   __SE0_OPEN(&(pX[0]), se0Params);
   __SE1_OPEN(&(pSf[0]), se0Params);
   __SA0_OPEN(sa0Params);
   /* __SA1_OPEN (sa1Params); */

   CV var0, var1;
   CV temp0, temp1;
   CV sFA, sFB;
   CV regStore0;

   __vpred tmp;
   CV     *addr;

   uint32_t i            = 0;
   uint32_t elementCount = c7x::element_count_of<CV>::value;

#pragma MUST_ITERATE(8, , 8)
#pragma UNROLL(8)
   for (i = 0; i < ((numPoints >> 1) + elementCount - 1) / (elementCount); i++) {
      var0 = c7x::strm_eng<0, CV>::get_adv();
      var1 = c7x::strm_eng<0, CV>::get_adv();

      sFA = c7x::strm_eng<1, CV>::get_adv();
      sFB = c7x::strm_eng<1, CV>::get_adv();

      temp0 = (__complex_multiply(var0, c7x::as_cfloat_vec(sFA)));
      temp1 = (__complex_multiply(var1, c7x::as_cfloat_vec(sFB)));

      regStore0 = temp0 + temp1;
      tmp       = c7x::strm_agen<0, CV>::get_vpred();
      addr      = c7x::strm_agen<0, CV>::get_adv(&pXFFT[0]);
      __vstore_pred(tmp, addr, regStore0);
   }

   __SA0_CLOSE();
   __SE0_CLOSE();
   __SE1_CLOSE();

   /* printf ("\nXFFT_ci:\n"); */
   /* for (i = 0; i < numPoints; i++) { */
   /*    printf ("%.2f ", pXFFT[i]); */
   /* } */
   status = FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec((FFTLIB_kernelHandle) &pKerPrivArgs->fftPrivArgs, pXFFT, pW, pY);

   return status;
}
