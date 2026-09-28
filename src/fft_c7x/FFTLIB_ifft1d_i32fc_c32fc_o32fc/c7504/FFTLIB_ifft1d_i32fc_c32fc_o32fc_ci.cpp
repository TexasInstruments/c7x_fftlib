// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "../../../common/c71/FFTLIB_debug.h"
#include "../FFTLIB_ifft1d_i32fc_c32fc_o32fc_priv.h"
#include "../../../common/FFTLIB_permute.h"

#define TRACE_ON (0)
#define LAST_LOOP_UNROLL 0

#define DFTTW1 (0.30901699437494745f)  /* cos(72)  */
#define DFTTW2 (-0.80901699437494734f) /* cos(144) */
#define DFTTW3 (0.95105651629515353f)  /* sin(72)  */
#define DFTTW4 (0.58778525229247325f)  /* sin(144) */

#define RADIX3_DFTTW1 (-0.5f)                /* cos(120) */
#define RADIX3_DFTTW2 (0.86602540378443871f) /* sin(120) */

#if TRACE_ON
#include "../../../common/printv.h"
#include <stdio.h>
#endif

// CODE_SECTION(FFTLIB_ifft1d,              ".text:optimized")
// CODE_SECTION(FFTLIB_ifft1d_core,         ".text:optimized")
// CODE_SECTION(FFTLIB_ifft1d_checkParams,  ".text:optimized")

#define SE_PARAM_BASE (0x0000)
/* SE params for radix-5 */
#define SE_RADIX5_PARAM_OFFSET (SE_PARAM_BASE)
#define SE_RADIX5_TWID_PARAM_OFFSET (SE_RADIX5_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE0_RADIX5_REORDER_PARAM_OFFSET (SE_RADIX5_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE1_RADIX5_REORDER_PARAM_OFFSET (SE0_RADIX5_REORDER_PARAM_OFFSET + SE_PARAM_SIZE)
/* SA params for radix-5 */
#define SA_RADIX5_PARAM_OFFSET (SE1_RADIX5_REORDER_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_RADIX5_REORDER_PARAM_OFFSET (SA_RADIX5_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA1_RADIX5_REORDER_PARAM_OFFSET (SA0_RADIX5_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA2_RADIX5_REORDER_PARAM_OFFSET (SA1_RADIX5_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
/* SE params for radix-3 */
#define SE_RADIX3_PARAM_OFFSET (SA2_RADIX5_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_RADIX3_TWID_PARAM_OFFSET (SE_RADIX3_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE0_RADIX3_REORDER_PARAM_OFFSET (SE_RADIX3_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
/* SA params for radix-3 */
#define SA_RADIX3_PARAM_OFFSET (SE0_RADIX3_REORDER_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_RADIX3_REORDER_PARAM_OFFSET (SA_RADIX3_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA1_RADIX3_REORDER_PARAM_OFFSET (SA0_RADIX3_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
/* SE params for radix-4 / radix-2 */
#define SE_LOOP1_PARAM_OFFSET (SA1_RADIX3_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_LOOP2_PARAM_OFFSET (SE_LOOP1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP3_PARAM_OFFSET (SE_LOOP2_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP4_PARAM_OFFSET (SE_LOOP3_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP5_PARAM_OFFSET (SE_LOOP4_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_TWID_PARAM_OFFSET (SE_LOOP5_PARAM_OFFSET + SE_PARAM_SIZE)
/* SA params for radix-4 / radix-2 */
#define SA_LOOP1_PARAM_OFFSET (SE_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA_LOOP2_PARAM_OFFSET (SA_LOOP1_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA_LOOP3_PARAM_OFFSET (SA_LOOP2_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_CONJ_LOOP_PARAM_OFFSET (SA_LOOP3_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA_CONJ_LOOP_PARAM_OFFSET (SE_CONJ_LOOP_PARAM_OFFSET + SE_PARAM_SIZE)


typedef typename c7x::cfloat_vec CV;
typedef CV                      *CVP;

typedef typename c7x::float_vec V;
typedef V                      *VP;

void ifft_i32fc_o32fc_conjugate_init_ci(void *pX, uint32_t size, void *pBlock)
{
   __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();

   se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT  = __SE_DIMFMT_1D;
   se0_param.ICNT0   = size;

   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_CONJ_LOOP_PARAM_OFFSET)) = se0_param;

   sa0_param.ICNT0  = size;
   sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
   sa0_param.DIMFMT = __SA_DIMFMT_1D;

   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_CONJ_LOOP_PARAM_OFFSET)) = sa0_param;
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixPowOf2_init_ci(FFTLIB_kernelHandle                             handle,
                                                    const FFTLIB_bufParams1D_t                     *bufParamsX,
                                                    const FFTLIB_bufParams1D_t                     *bufParamsW,
                                                    const FFTLIB_bufParams1D_t                     *bufParamsY,
                                                    const FFTLIB_ifft1d_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;

   uint32_t         numPoints       = pKerPrivArgs->numPoints;
   uint32_t         numPointsPerDft = numPoints;
   uint32_t         numBitRevGrps   = pKerPrivArgs->numBitRevGrps;
   uint32_t         bitRevPoints    = pKerPrivArgs->bitRevPoints;
   uint32_t         seCnt1          = numPoints >> 2;
   uint32_t         seCnt2          = numPoints >> 4;
   uint32_t         seCnt3          = 1;
   uint32_t         seCnt4          = bitRevPoints >> 2;
   uint32_t         elementSize     = c7x::element_count_of<c7x::cfloat_vec>::value;
   __SE_TEMPLATE_v1 se0_param       = __gen_SE_TEMPLATE_v1();
   __SE_TEMPLATE_v1 se1_param       = __gen_SE_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa0_param       = __gen_SA_TEMPLATE_v1();

   ifft_i32fc_o32fc_conjugate_init_ci(NULL, numPoints, pBlock);

   /* printf ("elementSize: %d\n", elementSize); */
   /* se0_param = (0); */
   se0_param.ICNT0 = elementSize;
   se0_param.ICNT1 = 2; /* Quarters fetched in order 0, N/2, N/4, 3N/4 */
   se0_param.DIM1  = seCnt1 << 1;
   se0_param.ICNT2 = 2;
   se0_param.DIM2  = seCnt1;
   se0_param.ICNT3 = seCnt2; /* Number of 8-point fetches within each  */
   se0_param.DIM3  = elementSize;
   se0_param.ICNT4 = seCnt3; /* Number of DFT's  */
   se0_param.DIM4  = numPointsPerDft;

   se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT  = __SE_DIMFMT_5D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP1_PARAM_OFFSET)) = se0_param;

   /* se1_param = (0); */
   se1_param.ICNT0 = elementSize;
   se1_param.ICNT1 = 3;
   se1_param.DIM1  = seCnt1; /* Twiddle factors for x1, x2 and x3      */
   se1_param.ICNT2 = seCnt2; /* Number of 8-point fetches within each  */
   se1_param.DIM2  = elementSize;
   se1_param.ICNT3 = seCnt3; /* Number of DFT's                        */
   se1_param.DIM3  = 0;

   se1_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se1_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
   se1_param.DIMFMT  = __SE_DIMFMT_4D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TWID_PARAM_OFFSET)) = se1_param;

   /* sa0_param = (0); */
   sa0_param.ICNT0 = elementSize;
   sa0_param.ICNT1 = 4;
   sa0_param.DIM1  = seCnt1; /* Save to each of the 4 quarters         */
   sa0_param.ICNT2 = seCnt2; /* Number of 8-point stores within each   */
   sa0_param.DIM2  = elementSize;
   sa0_param.ICNT3 = seCnt3;
   sa0_param.DIM3  = numPointsPerDft; /* Number of DFT's                */

   sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
   sa0_param.DIMFMT = __SA_DIMFMT_4D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP1_PARAM_OFFSET)) = sa0_param;

   /* se0_param = (0); */
   se0_param.ICNT0 = elementSize; /* Fetch first two quarters */
   se0_param.ICNT1 = 1;
   se0_param.DIM1  = 16; /* Process two 16-point DFTs in one shot  */
   se0_param.ICNT2 = seCnt2;
   se0_param.DIM2  = 16; /* Half the number of DFT's               */

   se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   /* se0_param.TRANSPOSE = */
   /*     __SE_TRANSPOSE_128BIT; /\* Using 256BIT transpose required  *\/ */
   /*                            /\* 16-byte alignment on pX          *\/ */
   se0_param.VECLEN = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT = __SE_DIMFMT_3D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP2_PARAM_OFFSET)) = se0_param;

   /* sa0_param = (0); */
   sa0_param.ICNT0 = numPoints;

   sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
   sa0_param.DIMFMT = __SA_DIMFMT_1D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP2_PARAM_OFFSET)) = sa0_param;

   /* se0_param = (0); */
   se0_param       = __gen_SE_TEMPLATE_v1();
   se0_param.ICNT0 = numPoints;

   se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
   se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT  = __SE_DIMFMT_1D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET)) = se0_param;

   /* sa0_param = (0); */
   sa0_param.ICNT0 = numPoints;

   sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
   sa0_param.DIMFMT = __SA_DIMFMT_1D;
   *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET)) = sa0_param;

   /* se0_param = (0); */
   se0_param.ICNT0 = seCnt4; /* Fetch consecutive four points for DFT  */
   se0_param.ICNT1 = elementSize;
   se0_param.DIM1  = seCnt4;
   se0_param.ICNT2 = numBitRevGrps;
   se0_param.DIM2  = bitRevPoints;
   /* Fetch 8 points separated by            */ /* (numPoints >>
                                                            3). This fetch
                                                            pattern   */
   /* can be used for bit reversal           */

   se0_param.ELETYPE   = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
   se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;
   se0_param.VECLEN    = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT    = __SE_DIMFMT_3D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP4_PARAM_OFFSET)) = se0_param;

   /* se0_param = (0); */
   se0_param.ICNT0 = seCnt4;
   se0_param.ICNT1 = elementSize;
   se0_param.DIM1  = seCnt4;
   se0_param.ICNT2 = numBitRevGrps;
   se0_param.DIM2  = bitRevPoints;

   /* Fetch 8 points separated by            */ /* (numPoints >>
                                                            3). This fetch
                                                            pattern   */
   /* can be used for bit reversal           */

   se0_param.ELETYPE   = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
   se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;
   se0_param.VECLEN    = c7x::se_veclen<c7x::cfloat_vec>::value;
   se0_param.DIMFMT    = __SE_DIMFMT_3D;
   *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP5_PARAM_OFFSET)) = se0_param;

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixNonPowOf2_init_ci(FFTLIB_kernelHandle                             handle,
                                                       const FFTLIB_bufParams1D_t                     *bufParamsX,
                                                       const FFTLIB_bufParams1D_t                     *bufParamsW,
                                                       const FFTLIB_bufParams1D_t                     *bufParamsY,
                                                       const FFTLIB_ifft1d_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;

   {
      uint32_t         numPoints;
      uint32_t         numRadix5Stages = pKerPrivArgs->numRadix5Stages;
      uint32_t         numRadix3Stages = pKerPrivArgs->numRadix3Stages;
      uint32_t         numRadix4Stages = pKerPrivArgs->numRadix4Stages;
      uint32_t         numRadix2Stages = pKerPrivArgs->numRadix2Stages;
      __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
      __SE_TEMPLATE_v1 se1_param = __gen_SE_TEMPLATE_v1();
      __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();

      numPoints = bufParamsX->dim_x >> 1;

      ifft_i32fc_o32fc_conjugate_init_ci(NULL, numPoints, pBlock);

      uint32_t numBitRevGrps = 1U;
      uint32_t numDigitRevGrps = 1U;
      for (uint32_t s5 = 0U; s5 < numRadix5Stages; s5++)
      {
         numDigitRevGrps *= 5U;
         numBitRevGrps *= 5U;
      }
      for (uint32_t s3 = 0U; s3 < numRadix3Stages; s3++)
      {
         numBitRevGrps *= 3U;
      }
      
      uint32_t bitRevPoints = numPoints / numBitRevGrps;
      uint32_t digitRevNumPoints = numPoints/numDigitRevGrps;


      pKerPrivArgs->numBitRevGrps   = numBitRevGrps;
      pKerPrivArgs->bitRevPoints    = bitRevPoints;
      pKerPrivArgs->pureRadix5      = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix3Stages == 0U && numRadix5Stages > 0U) ? 1U : 0U; /* pureRadix5 flag */
      pKerPrivArgs->pureRadix3      = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix5Stages == 0U && numRadix3Stages > 0U) ? 1U : 0U;

      pKerPrivArgs->r5Sa2IterCnt = 1U;
      pKerPrivArgs->r3Sa1IterCnt = 1U;

      uint32_t elementSize = c7x::element_count_of<c7x::cfloat_vec>::value;

      /* Configure Radix-5 SE/SA parameters (matching FFT structure) */
      if (numRadix5Stages > 0) {
         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 5;
         se0_param.DIM1  = numPoints / 5;
         se0_param.ICNT2 = numPoints / 5;
         se0_param.DIM2  = elementSize;
         se0_param.ICNT3 = numPoints / 5;
         se0_param.DIM3  = elementSize * (numPoints / 5);

         se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT  = __SE_DIMFMT_4D;
         se0_param.DECDIM1 = __SE_DECDIM_DIM2;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX5_PARAM_OFFSET)) = se0_param;

         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 4; /* 5 quarters(Offsets: 0, N/4, N/2, 3N/4, 4N/4) */
         se0_param.DIM1  = numPoints / 5;
         se0_param.ICNT2 = numPoints / 5;
         se0_param.DIM2  = elementSize;
         se0_param.ICNT3 = numPoints / 5;
         se0_param.DIM3  = 0;

         se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT  = __SE_DIMFMT_4D;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX5_TWID_PARAM_OFFSET)) = se0_param;
         se0_param.DECDIM1 = __SE_DECDIM_DIM0;

         sa0_param.ICNT0 = elementSize;
         sa0_param.ICNT1 = 5;
         sa0_param.DIM1  = numPoints / 5;
         sa0_param.ICNT2 = numPoints / 5;
         sa0_param.DIM2  = elementSize;
         sa0_param.ICNT3 = numPoints / 5;
         sa0_param.DIM3  = elementSize;

         sa0_param.VECLEN  = c7x::sa_veclen<c7x::cfloat_vec>::value;
         sa0_param.DIMFMT  = __SA_DIMFMT_4D;
         sa0_param.DECDIM1 = __SA_DECDIM_DIM2;
         *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_RADIX5_PARAM_OFFSET)) = sa0_param;
         sa0_param.DECDIM1 = __SA_DECDIM_DIM0;

         if (numPoints == 5) {
            se0_param.ICNT0 = 1;
            se0_param.ICNT1 = 5;
            se0_param.DIM1  = 1;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_2D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET)) = se0_param;

            sa0_param.ICNT0 = 1;
            sa0_param.ICNT1 = 5;
            sa0_param.DIM1  = 1;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            sa0_param.DIMFMT = __SA_DIMFMT_2D;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET)) = sa0_param;
         }
         else {
            se0_param.ICNT0     = numPoints / 5;
            se0_param.ICNT1     = elementSize;
            se0_param.DIM1      = numPoints / 5;

            se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_2D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET)) = se0_param;

            se0_param.ICNT0     = 1;
            se0_param.ICNT1     = numPoints / 5;
            se0_param.DIM1      = 1;
            se0_param.TRANSPOSE = __SE_TRANSPOSE_OFF;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_2D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_RADIX5_REORDER_PARAM_OFFSET)) = se0_param;

            sa0_param.ICNT0  = 4;
            sa0_param.DIMFMT = __SA_DIMFMT_1D;

            uint32_t dimStride = numPoints;
            if (numRadix4Stages == 0 && numRadix2Stages == 0 && numRadix3Stages == 0) {
               if (numRadix5Stages > 1) {
                  dimStride       /= 5U;
                  sa0_param.ICNT1  = 5;
                  sa0_param.DIM1   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_2D;
               }
               if (numRadix5Stages > 2) {
                  dimStride /= 5U;
                  sa0_param.ICNT2  = 5;
                  sa0_param.DIM2   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix5Stages > 3) {
                  dimStride /= 5U;
                  sa0_param.ICNT3  = 5;
                  sa0_param.DIM3   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix5Stages > 4) {
                  dimStride /= 5U;
                  sa0_param.ICNT4  = 5;
                  sa0_param.DIM4   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix5Stages > 5) {
                  dimStride /= 5U;
                  sa0_param.ICNT5  = 5;
                  sa0_param.DIM5   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
            }
            else{
               uint32_t numPointsRadix4 = numPoints;
               uint32_t stride          = 1U;
               while (numPointsRadix4 % 5 == 0) {
                  numPointsRadix4 = numPointsRadix4 / 5;
                  stride          = stride * 5U;
               }
               sa0_param.ICNT0 = 4;
               dimStride       = stride;
               if (numRadix5Stages >= 1) {
                  sa0_param.ICNT1  = numPointsRadix4;
                  sa0_param.DIM1   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_2D;
               }
               if (numRadix5Stages > 1) {
                  dimStride /= 5U;
                  sa0_param.ICNT2  = 5;
                  sa0_param.DIM2   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix5Stages > 2) {
                  dimStride /= 5U;
                  sa0_param.ICNT3  = 5;
                  sa0_param.DIM3   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix5Stages > 3) {
                  dimStride /= 5U;
                  sa0_param.ICNT4  = 5;
                  sa0_param.DIM4   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix5Stages > 4) {
                  dimStride /= 5U;
                  sa0_param.ICNT5  = 5;
                  sa0_param.DIM5   = dimStride;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
            }

            uint32_t r5Total   = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix3Stages == 0U) ? (numRadix5Stages - 1U) : numRadix5Stages;
            uint32_t r5DimCnt  = (r5Total > 5U) ? (r5Total - 5U) : 0U;
            uint32_t i;

            /* SA2 for the digits outside SA0 */
            __SA_TEMPLATE_v1 sa2_param = __gen_SA_TEMPLATE_v1();
            uint32_t r5Sa2IterCnt = 1U;
            uint32_t sa2Stride    = dimStride / 5U;
            sa2_param.ICNT0  = 1;
            sa2_param.VECLEN = c7x::sa_veclen<cfloat>::value;
            sa2_param.DIMFMT = __SA_DIMFMT_1D;
            if (r5DimCnt > 0U) {
               sa2_param.ICNT1  = 5;
               sa2_param.DIM1   = sa2Stride;
               sa2_param.DIMFMT = __SA_DIMFMT_2D;
               sa2Stride       /= 5U;
            }
            if (r5DimCnt > 1U) {
               sa2_param.ICNT2  = 5;
               sa2_param.DIM2   = sa2Stride;
               sa2_param.DIMFMT = __SA_DIMFMT_3D;
               sa2Stride       /= 5U;
            }
            if (r5DimCnt > 2U) {
               sa2_param.ICNT3  = 5;
               sa2_param.DIM3   = sa2Stride;
               sa2_param.DIMFMT = __SA_DIMFMT_4D;
               sa2Stride       /= 5U;
            }
            if (r5DimCnt > 3U) {
               sa2_param.ICNT4  = 5;
               sa2_param.DIM4   = sa2Stride;
               sa2_param.DIMFMT = __SA_DIMFMT_5D;
               sa2Stride       /= 5U;
            }
            if (r5DimCnt > 4U) {
               sa2_param.ICNT5  = 5;
               sa2_param.DIM5   = sa2Stride;
               sa2_param.DIMFMT = __SA_DIMFMT_6D;
            }
            for (i = 0U; i < r5DimCnt; i++) {
               r5Sa2IterCnt *= 5U;
            }
            pKerPrivArgs->r5Sa2IterCnt = r5Sa2IterCnt;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET)) = sa2_param;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET)) = sa0_param;

            sa0_param.ICNT0  = 1;
            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX5_REORDER_PARAM_OFFSET)) = sa0_param;
         }
      }

      if (numRadix3Stages > 0) {
         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 3;
         se0_param.DIM1  = numPoints / 3;
         se0_param.ICNT2 = numPoints / 3;
         se0_param.DIM2  = elementSize;
         se0_param.ICNT3 = numPoints / 3;
         se0_param.DIM3  = elementSize * (numPoints / 3);

         se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT  = __SE_DIMFMT_4D;
         se0_param.DECDIM1 = __SE_DECDIM_DIM2;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX3_PARAM_OFFSET)) = se0_param;

         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 2; /* 5 quarters(Offsets: 0, N/4, N/2, 3N/4, 4N/4) */
         se0_param.DIM1  = numPoints / 3;
         se0_param.ICNT2 = numPoints / 3;
         se0_param.DIM2  = elementSize;
         se0_param.ICNT3 = numPoints / 3;
         se0_param.DIM3  = 0;

         se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT  = __SE_DIMFMT_4D;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX3_TWID_PARAM_OFFSET)) = se0_param;
         se0_param.DECDIM1 = __SE_DECDIM_DIM0;

         sa0_param.ICNT0 = elementSize;
         sa0_param.ICNT1 = 3;
         sa0_param.DIM1  = numPoints / 3;
         sa0_param.ICNT2 = numPoints / 3;
         sa0_param.DIM2  = elementSize;
         sa0_param.ICNT3 = numPoints / 3;
         sa0_param.DIM3  = elementSize;

         sa0_param.VECLEN  = c7x::sa_veclen<c7x::cfloat_vec>::value;
         sa0_param.DIMFMT  = __SA_DIMFMT_4D;
         sa0_param.DECDIM1 = __SA_DECDIM_DIM2;
         *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_RADIX3_PARAM_OFFSET)) = sa0_param;
         sa0_param.DECDIM1 = __SA_DECDIM_DIM0;

         __SA_TEMPLATE_v1 sa1_param = __gen_SA_TEMPLATE_v1();
         sa1_param.ICNT0  = 1;
         sa1_param.VECLEN = c7x::sa_veclen<cfloat>::value;
         sa1_param.DIMFMT = __SA_DIMFMT_1D;
         *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET)) = sa1_param;

         if (numPoints == 3) {
            se0_param.ICNT0 = 1;
            se0_param.ICNT1 = 3;
            se0_param.DIM1  = 1;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_2D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET)) = se0_param;

            sa0_param.ICNT0 = 1;
            sa0_param.ICNT1 = 3;
            sa0_param.DIM1  = 1;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            sa0_param.DIMFMT = __SA_DIMFMT_2D;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET)) = sa0_param;
         }
         else {
            se0_param.ICNT0     = digitRevNumPoints / 3;
            se0_param.ICNT1     = 3;
            se0_param.DIM1      = digitRevNumPoints / 3;
            se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_2D;

            if(digitRevNumPoints > 1)
            {
               se0_param.ICNT2    = numDigitRevGrps;
               se0_param.DIM2     = digitRevNumPoints;
               se0_param.DIMFMT  = __SE_DIMFMT_3D;
            }
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET)) = se0_param;

            se0_param.TRANSPOSE = __SE_TRANSPOSE_OFF;
            sa0_param.ICNT0  = 3;
            sa0_param.DIMFMT = __SA_DIMFMT_1D;

            uint32_t dim3Stride = numPoints;
            if (numRadix4Stages == 0 && numRadix2Stages == 0 && numRadix5Stages == 0) {
               if (numRadix3Stages > 1) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT1  = 3;
                  sa0_param.DIM1   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_2D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 5) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT5  = 3;
                  sa0_param.DIM5   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
            }
            else if((numRadix4Stages > 0 || numRadix2Stages > 0 )&& numRadix5Stages == 0){
               uint32_t numPointsRadix4 = numPoints;
               uint32_t stride          = 1U;
               while (numPointsRadix4 % 3 == 0) {
                  numPointsRadix4 = numPointsRadix4 / 3;
                  stride          = stride * 3U;
               }

               sa0_param.ICNT0 = 3;
               dim3Stride      = stride;
               if (numRadix3Stages >= 1) {
                  sa0_param.ICNT1  = numPointsRadix4;
                  sa0_param.DIM1   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_2D;
               }
               if (numRadix3Stages > 1) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT5  = 3;
                  sa0_param.DIM5   = dim3Stride;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
            }
            else{
               uint32_t numPointsRadix4 = digitRevNumPoints;
               uint32_t stride          = 1U;

               while (numPointsRadix4 % 3 == 0) {
                  numPointsRadix4 = numPointsRadix4 / 3;
                  stride          = stride * 3U;
               }

               sa0_param.ICNT0 = 3;
               dim3Stride      = stride;
               if (numRadix3Stages >= 1) {
                  sa0_param.ICNT1  = numPointsRadix4;
                  sa0_param.DIM1   = dim3Stride;
                  sa0_param.ICNT2  = numDigitRevGrps;
                  sa0_param.DIM2   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 1) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.ICNT3  = numDigitRevGrps;
                  sa0_param.DIM3   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.ICNT4  = numDigitRevGrps;
                  sa0_param.DIM4   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride      /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.ICNT5  = numDigitRevGrps;
                  sa0_param.DIM5   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride     /= 3U;
                  sa0_param.ICNT5 = 3;
                  sa0_param.DIM5  = dim3Stride;
               }
            }

            uint32_t r3Total   = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix5Stages == 0U) ? (numRadix3Stages - 1U) : ((numRadix5Stages > 0U) ? (numRadix3Stages + 1U) : numRadix3Stages);
            uint32_t r3DimCnt  = (r3Total > 5U) ? (r3Total - 5U) : 0U;
            uint32_t i;

            uint32_t r3TailIcnt = 0U;
            uint32_t r3TailDim  = 0U;

            if ((numRadix5Stages > 0U) && (r3DimCnt > 0U)) {
               r3TailIcnt = numDigitRevGrps;
               r3TailDim  = digitRevNumPoints;
               r3DimCnt--;
            }

            /* SA1 for the digits outside SA0 */
            uint32_t r3Sa1DimCnt  = (r3DimCnt > 5U) ? 5U : r3DimCnt;
            uint32_t r3Sa1TailCnt = ((r3TailIcnt != 0U) && (r3Sa1DimCnt < 5U)) ? 1U : 0U;
            uint32_t r3Sa1Dims    = r3Sa1DimCnt + r3Sa1TailCnt;
            uint32_t r3Sa1IterCnt = 1U;
            uint32_t sa1Stride    = dim3Stride / 3U;
            if (r3Sa1Dims > 0U) {
               sa1_param.ICNT1  = (r3Sa1DimCnt > 0U) ? 3U : r3TailIcnt;
               sa1_param.DIM1   = (r3Sa1DimCnt > 0U) ? sa1Stride : r3TailDim;
               sa1_param.DIMFMT = __SA_DIMFMT_2D;
               sa1Stride       /= 3U;
            }
            if (r3Sa1Dims > 1U) {
               sa1_param.ICNT2  = (r3Sa1DimCnt > 1U) ? 3U : r3TailIcnt;
               sa1_param.DIM2   = (r3Sa1DimCnt > 1U) ? sa1Stride : r3TailDim;
               sa1_param.DIMFMT = __SA_DIMFMT_3D;
               sa1Stride       /= 3U;
            }
            if (r3Sa1Dims > 2U) {
               sa1_param.ICNT3  = (r3Sa1DimCnt > 2U) ? 3U : r3TailIcnt;
               sa1_param.DIM3   = (r3Sa1DimCnt > 2U) ? sa1Stride : r3TailDim;
               sa1_param.DIMFMT = __SA_DIMFMT_4D;
               sa1Stride       /= 3U;
            }
            if (r3Sa1Dims > 3U) {
               sa1_param.ICNT4  = (r3Sa1DimCnt > 3U) ? 3U : r3TailIcnt;
               sa1_param.DIM4   = (r3Sa1DimCnt > 3U) ? sa1Stride : r3TailDim;
               sa1_param.DIMFMT = __SA_DIMFMT_5D;
               sa1Stride       /= 3U;
            }
            if (r3Sa1Dims > 4U) {
               sa1_param.ICNT5  = (r3Sa1DimCnt > 4U) ? 3U : r3TailIcnt;
               sa1_param.DIM5   = (r3Sa1DimCnt > 4U) ? sa1Stride : r3TailDim;
               sa1_param.DIMFMT = __SA_DIMFMT_6D;
               sa1Stride       /= 3U;
            }
            for (i = 0U; i < r3Sa1DimCnt; i++) {
               r3Sa1IterCnt *= 3U;
            }
            if (r3Sa1TailCnt != 0U) {
               r3Sa1IterCnt *= r3TailIcnt;
            }
            pKerPrivArgs->r3Sa1IterCnt = r3Sa1IterCnt;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET)) = sa1_param;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET)) = sa0_param;
         }
      }

      if (numRadix4Stages > 0 || numRadix2Stages > 0) {
         status = FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixPowOf2_init_ci(handle, bufParamsX, bufParamsW, bufParamsY, pKerInitArgs);
      }
   }
   return (status);
}

__INLINE_FUNC(ifft_i32fc_o32fc_scaleAndConjugate)
static inline c7x::cfloat_vec
ifft_i32fc_o32fc_scaleAndConjugate(c7x::cfloat_vec in, c7x::float_vec scaleVec, c7x::ulong_vec xorVec)
{
   return (c7x::as_cfloat_vec(scaleVec * c7x::as_float_vec(c7x::as_ulong_vec(in) ^ xorVec)));
}

void ifft_i32fc_o32fc_conjugate_exec_ci(void *pX, c7x::ulong_vec xorVec, uint32_t size, void *pBlock)
{

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;
   cfloat *restrict pXLocal = (cfloat *) pX;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_CONJ_LOOP_PARAM_OFFSET));

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_CONJ_LOOP_PARAM_OFFSET));

   __SE0_OPEN(pX, se0_param);
   __SA0_OPEN(sa0_param);

   uint32_t i = 0;
   uint32_t loopCount = (size + c7x::element_count_of<c7x::cfloat_vec>::value - 1) / c7x::element_count_of<c7x::cfloat_vec>::value;
   c7x::cfloat_vec regIn, regStore;
   float           scale    = 1.0f;
   c7x::float_vec  scaleVec = __vload_dup(&scale);

   __vpred tmp;
   CV     *addr;

   for (i = 0; i < loopCount; i++) {
      regIn = c7x::strm_eng<0, c7x::cfloat_vec>::get_adv();
      /* FFTLIB_debugPrintFloatVector (c7x::as_float_vec (regIn)); */

      regStore = ifft_i32fc_o32fc_scaleAndConjugate(regIn, scaleVec, xorVec);
      /* FFTLIB_debugPrintFloatVector (c7x::as_float_vec (regStore)); */

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(&pXLocal[0]);
      __vstore_pred(tmp, addr, regStore);
   }

   __SE0_CLOSE();
   __SA0_CLOSE();
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                    FFTLIB_F32         *pX,
                                                    FFTLIB_F32         *pW,
                                                    FFTLIB_F32         *pY)
{
   uint32_t         k;
   FFTLIB_STATUS    status = FFTLIB_SUCCESS;
   uint32_t         numPoints;
   uint32_t         numPointsPerDft;
   uint32_t         numLeadingZeros;
   uint32_t         bitRevOffset;
   uint32_t         seCnt1, seCnt2, seCnt3;
   __SE_TEMPLATE_v1 se0_param;
   __SE_TEMPLATE_v1 se1_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *restrict pWLocal;
   cfloat *restrict pY0;
   cfloat *restrict pY1;
   cfloat *restrict pY2;
   cfloat *restrict pY3;
   cfloat *restrict pY4;
   cfloat *restrict pY5;
   cfloat *restrict pY6;
   cfloat *restrict pY7;

   CV     vX_0, vX_N_4, vX_N_2, vX_3N_4;
   CV     vSum1, vSum2, vDiff1, vDiff2;
   CV     vTwX1, vTwX2, vTwX3;
   CV     vX0Temp, vX1Temp, vX2Temp, vX3Temp;
   CV     vX0, vX1, vX2, vX3;
   CV     vX_0_1, vX_N_4_1, vX_N_2_1, vX_3N_4_1;
   CV     vSum1_1, vSum2_1, vDiff1_1, vDiff2_1;
   CV     vX0_1, vX1_1, vX2_1, vX3_1;
   CV     vX0_2PtDft_1, vX0_2PtDft_2;
   CV     vX1_2PtDft_1, vX1_2PtDft_2;
   CV     vX2_2PtDft_1, vX2_2PtDft_2;
   CV     vX3_2PtDft_1, vX3_2PtDft_2;
   cfloat twTemp;

   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs  = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock        = pKerPrivArgs->bufPblock;
   uint32_t                                  numBitRevGrps = pKerPrivArgs->numBitRevGrps;
   uint32_t                                  bitRevPoints  = pKerPrivArgs->bitRevPoints;
   cfloat *restrict                          pSrc          = (cfloat *) pX;
   cfloat *restrict                          pDst          = (cfloat *) pY;

   numPoints       = pKerPrivArgs->numPoints;
   numPointsPerDft = bitRevPoints;
   pWLocal         = (cfloat *) pW;

   float          scale    = pKerPrivArgs->scale;
   c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVecNoSwap = (c7x::ulong_vec)(0x8000000000000000);

#else
   c7x::ulong_vec xorVecNoSwap = (0x8000000000000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP1_PARAM_OFFSET));
   se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TWID_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP1_PARAM_OFFSET));
   seCnt1    = numPointsPerDft >> 2;
   seCnt2    = numPointsPerDft >> 4;
   seCnt3    = numPoints / numPointsPerDft;

   while (numPointsPerDft >= 16) {
      /* TODO OPT: Calculate params upfront in init function,
      *           rather than generating SE params on the fly here */
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = seCnt1 << 1; /* Quarters in order 0, N/2, N/4, 3N/4 */
      se0_param.ICNT2 = 2;
      se0_param.DIM2  = seCnt1;
      se0_param.ICNT3 = seCnt2;
      se0_param.DIM3  = 4;
      /* Number of 8-point fetches within       */ /* each quarter */
      se0_param.ICNT4 = seCnt3;
      se0_param.DIM4  = numPointsPerDft; /* Number of DFT's               */
      __SE0_OPEN((void *) pSrc, se0_param);

      se1_param.ICNT1 = 3;
      se1_param.DIM1  = seCnt1; /* Twiddle factors for x1, x2 and x3      */
      se1_param.ICNT2 = seCnt2; /* Number of 8-point fetches within each  */
      se1_param.DIM2  = 4;      /* quarter                                */
      se1_param.ICNT3 = seCnt3; /* Number of DFT's                        */
      se1_param.DIM3  = 0;
      __SE1_OPEN((void *) pWLocal, se1_param);

      sa0_param.ICNT1 = 4;
      sa0_param.DIM1  = /* Save to each of the 4 quarters         */ seCnt1;
      sa0_param.ICNT2 = seCnt2;
      sa0_param.DIM2  = 4;
      /* Number of 8-point stores within        */ /* each quarter */
      sa0_param.ICNT3 = seCnt3;
      sa0_param.DIM3  = numPointsPerDft;
      /* Number of DFT's                        */
      __SA0_OPEN(sa0_param);

      /* Loop is unrolled twice for better optimization */
      for (k = 0; k < numPoints; k += 32) {

         /* First iteration of loop unroll */
         vX_0    = c7x::strm_eng<0, CV>::get_adv();
         vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
         vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
         vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

         vSum1  = vX_0 + vX_N_2;
         vSum2  = vX_N_4 + vX_3N_4;
         vDiff1 = vX_0 - vX_N_2;
         vDiff2 = vX_N_4 - vX_3N_4;

         vTwX1 = c7x::strm_eng<1, CV>::get_adv();
         vTwX2 = c7x::strm_eng<1, CV>::get_adv();
         vTwX3 = c7x::strm_eng<1, CV>::get_adv();

         vX0Temp = vSum1 + vSum2;
         vX1Temp = vDiff1 - __vcrot90sp_vv(vDiff2);
         vX2Temp = vSum1 - vSum2;
         vX3Temp = vDiff1 + __vcrot90sp_vv(vDiff2);

         vX0 = vX0Temp;
         vX1 = __complex_multiply(vX1Temp, vTwX1);
         vX2 = __complex_multiply(vX2Temp, vTwX2);
         vX3 = __complex_multiply(vX3Temp, vTwX3);

         /* __SA0ADV(CV, pXLocal) = vX0; */
         /* __SA0ADV(CV, pXLocal) = vX2; */
         /* __SA0ADV(CV, pXLocal) = vX1; */
         /* __SA0ADV(CV, pXLocal) = vX3; */

         __vpred tmp;
         CVP     addr;
         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX0);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX2);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX1);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX3);

         /* Second iteration of loop unroll */

         vX_0    = c7x::strm_eng<0, CV>::get_adv();
         vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
         vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
         vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

         vSum1  = vX_0 + vX_N_2;
         vSum2  = vX_N_4 + vX_3N_4;
         vDiff1 = vX_0 - vX_N_2;
         vDiff2 = vX_N_4 - vX_3N_4;

         vTwX1 = c7x::strm_eng<1, CV>::get_adv();
         vTwX2 = c7x::strm_eng<1, CV>::get_adv();
         vTwX3 = c7x::strm_eng<1, CV>::get_adv();

         vX0Temp = vSum1 + vSum2;
         vX1Temp = vDiff1 - __vcrot90sp_vv(vDiff2);
         vX2Temp = vSum1 - vSum2;
         vX3Temp = vDiff1 + __vcrot90sp_vv(vDiff2);

         vX0 = vX0Temp;
         vX1 = __complex_multiply(vX1Temp, vTwX1);
         vX2 = __complex_multiply(vX2Temp, vTwX2);
         vX3 = __complex_multiply(vX3Temp, vTwX3);

         /* __SA0ADV(CV, pXLocal) = vX0; */
         /* __SA0ADV(CV, pXLocal) = vX2; */
         /* __SA0ADV(CV, pXLocal) = vX1; */
         /* __SA0ADV(CV, pXLocal) = vX3; */

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX0);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX2);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX1);

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, vX3);
      }
      __SA0_CLOSE();
      __SE0_CLOSE();
      __SE1_CLOSE();

      numPointsPerDft >>= 2;
      pWLocal += numPointsPerDft * 3;
      seCnt1 >>= 2;
      seCnt2 >>= 2;
      seCnt3 <<= 2;
      /* printf ("\n\n"); */
      /* for (int32_t u = 0; u < 64 * 2; u++) { */
      /*    printf ("%f, ", ((float *) pX)[u]); */
      /* } */
   }
   if (numPointsPerDft == 4) {
      /* 4-point stage with bit-reversal */
      numLeadingZeros = __norm((int32_t) (bitRevPoints - 1)) + 1;

      se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP4_PARAM_OFFSET));
      __SE0_OPEN((void *) (pSrc), se0_param);

      for (uint32_t grp = 0U; grp < numBitRevGrps; grp++) {
         uint32_t grpOffset = grp * bitRevPoints;

         /* pY0 = &pYLocal[0x00000000u]; */
         /* pY1 = &pYLocal[0x40000000u >> numLeadingZeros]; */
         /* pY2 = &pYLocal[0x80000000u >> numLeadingZeros]; */
         /* pY3 = &pYLocal[0xC0000000u >> numLeadingZeros]; */

         pY0 = (cfloat *) (pDst + grpOffset);
         pY1 = (cfloat *) (pDst + grpOffset + (0x40000000u >> numLeadingZeros));
         pY2 = (cfloat *) (pDst + grpOffset + (0x80000000u >> numLeadingZeros));
         pY3 = (cfloat *) (pDst + grpOffset + (0xC0000000u >> numLeadingZeros));

#ifdef LAST_LOOP_UNROLL
         /* pY4 = &pYLocal[0x20000000u >> numLeadingZeros]; */
         /* pY5 = &pYLocal[0x60000000u >> numLeadingZeros]; */
         /* pY6 = &pYLocal[0xA0000000u >> numLeadingZeros]; */
         /* pY7 = &pYLocal[0xE0000000u >> numLeadingZeros]; */

         pY4 = (cfloat *) (pDst + grpOffset + (0x20000000u >> numLeadingZeros));
         pY5 = (cfloat *) (pDst + grpOffset + (0x60000000u >> numLeadingZeros));
         pY6 = (cfloat *) (pDst + grpOffset + (0xA0000000u >> numLeadingZeros));
         pY7 = (cfloat *) (pDst + grpOffset + (0xE0000000u >> numLeadingZeros));
#endif

#if 1
         for (k = 0; k < (int32_t) (bitRevPoints >> 2); k += 8)
#else
         for (k = 0; k < (int32_t) (bitRevPoints >> 2); k += 4)
#endif
         {
            bitRevOffset = __bit_reverse(k) >> numLeadingZeros;

            vX_0    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
            vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
            vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

            vSum1  = vX_0 + vX_N_2;
            vSum2  = vX_N_4 + vX_3N_4;
            vDiff1 = vX_0 - vX_N_2;
            vDiff2 = vX_N_4 - vX_3N_4;

            vX0 = vSum1 + vSum2;
            vX1 = vDiff1 - __vcrot270sp_vv(vDiff2);
            vX2 = vSum1 - vSum2;
            vX3 = vDiff1 + __vcrot270sp_vv(vDiff2);

            vX0 = ifft_i32fc_o32fc_scaleAndConjugate(vX0, scaleVec, xorVecNoSwap);
            vX1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1, scaleVec, xorVecNoSwap);
            vX2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2, scaleVec, xorVecNoSwap);
            vX3 = ifft_i32fc_o32fc_scaleAndConjugate(vX3, scaleVec, xorVecNoSwap);

            __vstore_reverse_bit((VP) (pY0 + bitRevOffset), c7x::reinterpret<V>(vX0));
            __vstore_reverse_bit((VP) (pY1 + bitRevOffset), c7x::reinterpret<V>(vX1));
            __vstore_reverse_bit((VP) (pY2 + bitRevOffset), c7x::reinterpret<V>(vX2));
            __vstore_reverse_bit((VP) (pY3 + bitRevOffset), c7x::reinterpret<V>(vX3));

#if 1
            vX_0_1    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_4_1  = c7x::strm_eng<0, CV>::get_adv();
            vX_N_2_1  = c7x::strm_eng<0, CV>::get_adv();
            vX_3N_4_1 = c7x::strm_eng<0, CV>::get_adv();

            vSum1_1  = vX_0_1 + vX_N_2_1;
            vSum2_1  = vX_N_4_1 + vX_3N_4_1;
            vDiff1_1 = vX_0_1 - vX_N_2_1;
            vDiff2_1 = vX_N_4_1 - vX_3N_4_1;

            vX0_1 = vSum1_1 + vSum2_1;
            vX1_1 = vDiff1_1 - __vcrot270sp_vv(vDiff2_1);
            vX2_1 = vSum1_1 - vSum2_1;
            vX3_1 = vDiff1_1 + __vcrot270sp_vv(vDiff2_1);

            vX0_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX0_1, scaleVec, xorVecNoSwap);
            vX1_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1_1, scaleVec, xorVecNoSwap);
            vX2_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX2_1, scaleVec, xorVecNoSwap);
            vX3_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX3_1, scaleVec, xorVecNoSwap);

            __vstore_reverse_bit((VP) (pY4 + bitRevOffset), c7x::reinterpret<V>(vX0_1));
            __vstore_reverse_bit((VP) (pY5 + bitRevOffset), c7x::reinterpret<V>(vX1_1));
            __vstore_reverse_bit((VP) (pY6 + bitRevOffset), c7x::reinterpret<V>(vX2_1));
            __vstore_reverse_bit((VP) (pY7 + bitRevOffset), c7x::reinterpret<V>(vX3_1));
#endif
         }
      }
      __SE0_CLOSE();
         /* printf ("\nStage == 4\n"); */
         /* for (int32_t u = 0; u < 64 * 2; u++) { */
         /*    printf ("%f, ", ((float *) pY)[u]); */
         /* } */
   }
   else {
#if 1
      /* 4-point stage followed by 2-point stage with bit-reversal */
      numLeadingZeros = __norm((int32_t) (bitRevPoints - 1)) + 1;
#if __C7X_HOSTEM__
      pWLocal += 1;
      twTemp = *pWLocal;
      vTwX1  = CV(twTemp, twTemp, twTemp, twTemp);
#else
      pWLocal += 1;
      twTemp = *pWLocal;
      vTwX1  = (CV) (twTemp, twTemp, twTemp, twTemp);
#endif

#if __C7X_HOSTEM__
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX2  = CV(twTemp, twTemp, twTemp, twTemp);
#else
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX2  = (CV) (twTemp, twTemp, twTemp, twTemp);
#endif
#if __C7X_HOSTEM__
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX3  = CV(twTemp, twTemp, twTemp, twTemp);
#else
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX3  = (CV) (twTemp, twTemp, twTemp, twTemp);
#endif

      se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP5_PARAM_OFFSET));
      __SE0_OPEN((void *) (pSrc), se0_param);

      for (uint32_t grp = 0U; grp < numBitRevGrps; grp++) {
         uint32_t grpOffset = grp * bitRevPoints;

         /* pY0 = &pYLocal[0x00000000u]; */
         /* pY1 = &pYLocal[0x80000000u >> numLeadingZeros]; */
         /* pY2 = &pYLocal[0x20000000u >> numLeadingZeros]; */
         /* pY3 = &pYLocal[0xA0000000u >> numLeadingZeros]; */
         /* pY4 = &pYLocal[0x40000000u >> numLeadingZeros]; */
         /* pY5 = &pYLocal[0xC0000000u >> numLeadingZeros]; */
         /* pY6 = &pYLocal[0x60000000u >> numLeadingZeros]; */
         /* pY7 = &pYLocal[0xE0000000u >> numLeadingZeros]; */

         pY0 = (cfloat *) (pDst + grpOffset);
         pY1 = (cfloat *) (pDst + grpOffset + (0x80000000u >> numLeadingZeros));
         pY2 = (cfloat *) (pDst + grpOffset + (0x20000000u >> numLeadingZeros));
         pY3 = (cfloat *) (pDst + grpOffset + (0xA0000000u >> numLeadingZeros));
         pY4 = (cfloat *) (pDst + grpOffset + (0x40000000u >> numLeadingZeros));
         pY5 = (cfloat *) (pDst + grpOffset + (0xC0000000u >> numLeadingZeros));
         pY6 = (cfloat *) (pDst + grpOffset + (0x60000000u >> numLeadingZeros));
         pY7 = (cfloat *) (pDst + grpOffset + (0xE0000000u >> numLeadingZeros));

         for (k = 0; k < (int32_t) (bitRevPoints >> 2); k += 8) {
            bitRevOffset = __bit_reverse(k) >> numLeadingZeros;

            vX_0      = c7x::strm_eng<0, CV>::get_adv();
            vX_0_1    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_4    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_4_1  = c7x::strm_eng<0, CV>::get_adv();
            vX_N_2    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_2_1  = c7x::strm_eng<0, CV>::get_adv();
            vX_3N_4   = c7x::strm_eng<0, CV>::get_adv();
            vX_3N_4_1 = c7x::strm_eng<0, CV>::get_adv();

            vSum1  = vX_0 + vX_N_2;
            vSum2  = vX_N_4 + vX_3N_4;
            vDiff1 = vX_0 - vX_N_2;
            vDiff2 = vX_N_4 - vX_3N_4;

            vX0 = vSum1 + vSum2;
            vX1 = vDiff1 - __vcrot270sp_vv(vDiff2);
            vX2 = vSum1 - vSum2;
            vX3 = vDiff1 + __vcrot270sp_vv(vDiff2);

            vSum1_1  = vX_0_1 + vX_N_2_1;
            vSum2_1  = vX_N_4_1 + vX_3N_4_1;
            vDiff1_1 = vX_0_1 - vX_N_2_1;
            vDiff2_1 = vX_N_4_1 - vX_3N_4_1;

            vX0Temp = vSum1_1 + vSum2_1;
            vX1Temp = vDiff1_1 - __vcrot270sp_vv(vDiff2_1);
            vX2Temp = vSum1_1 - vSum2_1;
            vX3Temp = vDiff1_1 + __vcrot270sp_vv(vDiff2_1);

            vX0_1 = vX0Temp;
            vX1_1 = __complex_conjugate_multiply(vTwX1, vX1Temp);
            vX2_1 = __complex_conjugate_multiply(vTwX2, vX2Temp);
            vX3_1 = __complex_conjugate_multiply(vTwX3, vX3Temp);

            vX0_2PtDft_1 = vX0 + vX0_1;
            vX0_2PtDft_2 = vX0 - vX0_1;
            vX1_2PtDft_1 = vX1 + vX1_1;
            vX1_2PtDft_2 = vX1 - vX1_1;
            vX2_2PtDft_1 = vX2 + vX2_1;
            vX2_2PtDft_2 = vX2 - vX2_1;
            vX3_2PtDft_1 = vX3 + vX3_1;
            vX3_2PtDft_2 = vX3 - vX3_1;

            vX0_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX0_2PtDft_1, scaleVec, xorVecNoSwap);
            vX0_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX0_2PtDft_2, scaleVec, xorVecNoSwap);
            vX1_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1_2PtDft_1, scaleVec, xorVecNoSwap);
            vX1_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX1_2PtDft_2, scaleVec, xorVecNoSwap);
            vX2_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX2_2PtDft_1, scaleVec, xorVecNoSwap);
            vX2_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2_2PtDft_2, scaleVec, xorVecNoSwap);
            vX3_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX3_2PtDft_1, scaleVec, xorVecNoSwap);
            vX3_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX3_2PtDft_2, scaleVec, xorVecNoSwap);

            __vstore_reverse_bit((VP) (pY0 + bitRevOffset), c7x::reinterpret<V>(vX0_2PtDft_1));
            __vstore_reverse_bit((VP) (pY1 + bitRevOffset), c7x::reinterpret<V>(vX0_2PtDft_2));
            __vstore_reverse_bit((VP) (pY2 + bitRevOffset), c7x::reinterpret<V>(vX1_2PtDft_1));
            __vstore_reverse_bit((VP) (pY3 + bitRevOffset), c7x::reinterpret<V>(vX1_2PtDft_2));
            __vstore_reverse_bit((VP) (pY4 + bitRevOffset), c7x::reinterpret<V>(vX2_2PtDft_1));
            __vstore_reverse_bit((VP) (pY5 + bitRevOffset), c7x::reinterpret<V>(vX2_2PtDft_2));
            __vstore_reverse_bit((VP) (pY6 + bitRevOffset), c7x::reinterpret<V>(vX3_2PtDft_1));
            __vstore_reverse_bit((VP) (pY7 + bitRevOffset), c7x::reinterpret<V>(vX3_2PtDft_2));
         }
      }
      __SE0_CLOSE();
#endif
   }

   return (status);
}

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec16_ci(FFTLIB_kernelHandle handle,
                                                        FFTLIB_F32         *pX,
                                                        FFTLIB_F32         *pW,
                                                        FFTLIB_F32         *pY)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;
   uint32_t                                  numPoints    = pKerPrivArgs->numPoints;
   cfloat *restrict                          pSrc         = (cfloat *) pX;
   cfloat *restrict                          pDst         = (cfloat *) pY;
   cfloat *restrict                          pWLocal      = (cfloat *) pW;
   uint32_t                                  numBitRevGrps = pKerPrivArgs->numBitRevGrps;
   uint32_t                                  bitRevPoints  = pKerPrivArgs->bitRevPoints;

   const uint32_t   numPointsPerDft = 16U;
   uint32_t         k;
   uint32_t         numLeadingZeros;
   uint32_t         bitRevOffset;
   uint32_t         seCnt1, seCnt2, seCnt3;
   __SE_TEMPLATE_v1 se0_param;
   __SE_TEMPLATE_v1 se1_param;
   __SA_TEMPLATE_v1 sa0_param;
   cfloat *restrict pY0;
   cfloat *restrict pY1;
   cfloat *restrict pY2;
   cfloat *restrict pY3;
   CV     vX_0, vX_N_4, vX_N_2, vX_3N_4;
   CV     vSum1, vSum2, vDiff1, vDiff2;
   CV     vTwX1, vTwX2, vTwX3;
   CV     vX0Temp, vX1Temp, vX2Temp, vX3Temp;
   CV     vX0, vX1, vX2, vX3;

   float          scale    = pKerPrivArgs->scale;
   c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVecNoSwap = (c7x::ulong_vec)(0x8000000000000000);

#else
   c7x::ulong_vec xorVecNoSwap = (0x8000000000000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TWID_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));

   seCnt1    = numPointsPerDft >> 2;
   seCnt2    = numPointsPerDft >> 4;
   seCnt3    = numPoints / numPointsPerDft;

   se1_param.DIM1  = seCnt1;
   se1_param.ICNT2 = seCnt2;
   se1_param.ICNT3 = seCnt3;
   
   __SE0_OPEN((void *) pSrc, se0_param);
   __SE1_OPEN((void *) pWLocal, se1_param);
   __SA0_OPEN(sa0_param);

   /* 16 + trip_cnt * 6 */
   for (k = 0; k < numPoints; k += 16) {
      vX_0    = c7x::strm_eng<0, CV>::get_adv();
      vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
      vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
      vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

      vSum1  = vX_0 + vX_N_2;
      vSum2  = vX_N_4 + vX_3N_4;
      vDiff1 = vX_0 - vX_N_2;
      vDiff2 = vX_N_4 - vX_3N_4;

      vTwX1 = c7x::strm_eng<1, CV>::get_adv();
      vTwX2 = c7x::strm_eng<1, CV>::get_adv();
      vTwX3 = c7x::strm_eng<1, CV>::get_adv();

      vX0Temp = vSum1 + vSum2;
      vX1Temp = vDiff1 - __vcrot90sp_vv(vDiff2);
      vX2Temp = vSum1 - vSum2;
      vX3Temp = vDiff1 + __vcrot90sp_vv(vDiff2);

      vX0 = vX0Temp;
      vX1 = __complex_multiply(vX1Temp, vTwX1);
      vX2 = __complex_multiply(vX2Temp, vTwX2);
      vX3 = __complex_multiply(vX3Temp, vTwX3);

      __vpred tmp;
      CVP     addr;
      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, vX0);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, vX2);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, vX1);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, vX3);
   }

   __SA0_CLOSE();
   __SE0_CLOSE();
   __SE1_CLOSE();

   numLeadingZeros = __norm((int32_t) (bitRevPoints - 1)) + 1;
   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP4_PARAM_OFFSET));

   __SE0_OPEN((void *) (pSrc), se0_param);

   for (uint32_t grp = 0U; grp < numBitRevGrps; grp++) 
   {
      uint32_t grpOffset = grp * bitRevPoints;

      pY0 = (cfloat *) (pDst + grpOffset);
      pY1 = (cfloat *) (pDst + grpOffset + (0x40000000u >> numLeadingZeros));
      pY2 = (cfloat *) (pDst + grpOffset + (0x80000000u >> numLeadingZeros));
      pY3 = (cfloat *) (pDst + grpOffset + (0xC0000000u >> numLeadingZeros));

      /* 18 + trip_cnt * 6 */
      for (k = 0; k < (int32_t) (bitRevPoints >> 2); k += 4)
      {
         bitRevOffset = __bit_reverse(k) >> numLeadingZeros;

         vX_0    = c7x::strm_eng<0, CV>::get_adv();
         vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
         vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
         vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

         vSum1  = vX_0 + vX_N_2;
         vSum2  = vX_N_4 + vX_3N_4;
         vDiff1 = vX_0 - vX_N_2;
         vDiff2 = vX_N_4 - vX_3N_4;

         vX0 = vSum1 + vSum2;
         vX1 = vDiff1 - __vcrot270sp_vv(vDiff2);
         vX2 = vSum1 - vSum2;
         vX3 = vDiff1 + __vcrot270sp_vv(vDiff2);

         vX0 = ifft_i32fc_o32fc_scaleAndConjugate(vX0, scaleVec, xorVecNoSwap);
         vX1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1, scaleVec, xorVecNoSwap);
         vX2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2, scaleVec, xorVecNoSwap);
         vX3 = ifft_i32fc_o32fc_scaleAndConjugate(vX3, scaleVec, xorVecNoSwap);

         __vstore_reverse_bit((VP) (pY0 + bitRevOffset), c7x::reinterpret<V>(vX0));
         __vstore_reverse_bit((VP) (pY1 + bitRevOffset), c7x::reinterpret<V>(vX1));
         __vstore_reverse_bit((VP) (pY2 + bitRevOffset), c7x::reinterpret<V>(vX2));
         __vstore_reverse_bit((VP) (pY3 + bitRevOffset), c7x::reinterpret<V>(vX3));
      }
   }
   __SE0_CLOSE();

   return FFTLIB_SUCCESS;
}

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec8_ci(FFTLIB_kernelHandle handle,
                                                       FFTLIB_F32         *pX,
                                                       FFTLIB_F32         *pW,
                                                       FFTLIB_F32         *pY)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;
   uint32_t                                  numPoints    = pKerPrivArgs->numPoints;
   cfloat *restrict                          pSrc         = (cfloat *) pX;
   cfloat *restrict                          pDst         = (cfloat *) pY;

   uint32_t         k;
   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   float          scale    = pKerPrivArgs->scale;
   c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));

   CV vec0, vec1, sum0, diff0, dj, lo, hi, p, m, vEven, vOdd;


   CV twid = CV(1,0, 0.7071,-0.7071, 0,-1, -0.7071,-0.7071);

   __SE0_OPEN((void *) pSrc, se0_param);
   __SA0_OPEN(sa0_param);

   /* 29 + trip_cnt * 11 */
   for(k=0; k<numPoints; k+=16)
   {
      /* unroll 1 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();
      vec1    = c7x::strm_eng<0, CV>::get_adv();

      sum0  = vec0 + vec1;
      diff0 = vec0 - vec1;
      dj    = __crot270(diff0);

      lo = c7x::reinterpret<CV>(__permute_low_low(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(diff0),c7x::reinterpret<c7x::uchar_vec>(sum0)));
      hi = c7x::reinterpret<CV>(__permute_high_high(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(dj),c7x::reinterpret<c7x::uchar_vec>(sum0)));

      p = lo + hi;
      m = lo - hi;

      vEven = c7x::reinterpret<CV>(__permute_even_even_long(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(m),c7x::reinterpret<c7x::uchar_vec>(p)));
      vOdd  = c7x::reinterpret<CV>(__permute_odd_odd_long(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(m),c7x::reinterpret<c7x::uchar_vec>(p)));

      vOdd = vOdd * twid;

      __vpred tmp;
      CVP     addr;
      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(vEven + vOdd, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(vEven - vOdd, scaleVec, xorVec));

      /* unroll 2 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();
      vec1    = c7x::strm_eng<0, CV>::get_adv();

      sum0  = vec0 + vec1;
      diff0 = vec0 - vec1;
      dj    = __crot270(diff0);

      lo = c7x::reinterpret<CV>(__permute_low_low(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(diff0),c7x::reinterpret<c7x::uchar_vec>(sum0)));
      hi = c7x::reinterpret<CV>(__permute_high_high(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(dj),c7x::reinterpret<c7x::uchar_vec>(sum0)));

      p = lo + hi;
      m = lo - hi;

      vEven = c7x::reinterpret<CV>(__permute_even_even_long(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(m),c7x::reinterpret<c7x::uchar_vec>(p)));
      vOdd  = c7x::reinterpret<CV>(__permute_odd_odd_long(FFTLIB_permCtrlIdentity, c7x::reinterpret<c7x::uchar_vec>(m),c7x::reinterpret<c7x::uchar_vec>(p)));

      vOdd = vOdd * twid;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(vEven + vOdd, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(vEven - vOdd, scaleVec, xorVec));
   }
   __SE0_CLOSE();
   __SA0_CLOSE();

   return FFTLIB_SUCCESS;
}

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec4_ci(FFTLIB_kernelHandle handle,
                                                       FFTLIB_F32         *pX,
                                                       FFTLIB_F32         *pW,
                                                       FFTLIB_F32         *pY)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;
   uint32_t                                  numPoints    = pKerPrivArgs->numPoints;
   cfloat *restrict                          pSrc         = (cfloat *) pX;
   cfloat *restrict                          pDst         = (cfloat *) pY;

   uint32_t         k;
   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   float          scale    = pKerPrivArgs->scale;
   c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));

   CV vec0, rVec0, sVec0, sum0, rsum0, sSum0, out;


   CV cw = CV(1,0, 1,0, 1,0, 0,-1);

   __SE0_OPEN((void *) pSrc, se0_param);
   __SA0_OPEN(sa0_param);

   /* 26 + trip_cnt * 11 */
   for(k=0; k < numPoints; k+=16)
   {
      /* unroll 1 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves,c7x::reinterpret<c7x::uchar_vec>(vec0)));

      sVec0 = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(vec0)) * FFTLIB_signHalves);

      sum0 = rVec0 + sVec0;

      sSum0 = sum0 * cw;
      rsum0 = __swap(sSum0);

      out = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(sSum0)) * FFTLIB_signPairs) + rsum0;

      __vpred tmp;
      CVP     addr;
      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred_reverse_bit(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec));

      /* unroll 2 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves,c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(vec0)) * FFTLIB_signHalves);

      sum0 = rVec0 + sVec0;

      sSum0 = sum0 * cw;
      rsum0 = __swap(sSum0);

      out = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(sSum0)) * FFTLIB_signPairs) + rsum0;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred_reverse_bit(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec));

      /* unroll 3 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves,c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(vec0)) * FFTLIB_signHalves);

      sum0 = rVec0 + sVec0;

      sSum0 = sum0 * cw;
      rsum0 = __swap(sSum0);

      out = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(sSum0)) * FFTLIB_signPairs) + rsum0;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred_reverse_bit(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec));

      /* unroll 4 */
      vec0    = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves,c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(vec0)) * FFTLIB_signHalves);

      sum0 = rVec0 + sVec0;

      sSum0 = sum0 * cw;
      rsum0 = __swap(sSum0);

      out = c7x::reinterpret<CV>((c7x::reinterpret<c7x::float_vec>(sSum0)) * FFTLIB_signPairs) + rsum0;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred_reverse_bit(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec));
   }
   __SE0_CLOSE();
   __SA0_CLOSE();

   return FFTLIB_SUCCESS;
}

FFTLIB_STATUS FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec2_ci(FFTLIB_kernelHandle handle,
                                                       FFTLIB_F32         *pX,
                                                       FFTLIB_F32         *pW,
                                                       FFTLIB_F32         *pY)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;
   uint32_t                                  numPoints    = pKerPrivArgs->numPoints;
   cfloat *restrict                          pSrc         = (cfloat *) pX;
   cfloat *restrict                          pDst         = (cfloat *) pY;

   uint32_t         k;
   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   float          scale    = pKerPrivArgs->scale;
   c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));


   CV vec0, rVec0, sVec0, out;

   __SE0_OPEN((void *) pSrc, se0_param);
   __SA0_OPEN(sa0_param);

   /* 12 + trip_cnt * 1 */
   for(k=0; k<numPoints; k+=4)
   {
      vec0    = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = __swap(vec0);
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(vec0) * FFTLIB_signPairs);
   
      out = rVec0 + sVec0;

      __vpred tmp;
      CVP     addr;
      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp,addr, ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec));
   }
   __SE0_CLOSE();
   __SA0_CLOSE();

   return FFTLIB_SUCCESS;
}

static inline void ifft_i32fc_o32fc_conjugateInput_ci(FFTLIB_kernelHandle handle, FFTLIB_F32 *pX)
{
   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;
   uint32_t                                  numPoints    = pKerPrivArgs->numPoints;

#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

   ifft_i32fc_o32fc_conjugate_exec_ci((void *) pX, xorVec, numPoints, pBlock);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_conjRadixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                        FFTLIB_F32         *pX,
                                                        FFTLIB_F32         *pW,
                                                        FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_conjExec16_ci(FFTLIB_kernelHandle handle,
                                              FFTLIB_F32         *pX,
                                              FFTLIB_F32         *pW,
                                              FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec16_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_conjExec8_ci(FFTLIB_kernelHandle handle,
                                             FFTLIB_F32         *pX,
                                             FFTLIB_F32         *pW,
                                             FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec8_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_conjExec4_ci(FFTLIB_kernelHandle handle,
                                             FFTLIB_F32         *pX,
                                             FFTLIB_F32         *pW,
                                             FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec4_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_conjExec2_ci(FFTLIB_kernelHandle handle,
                                             FFTLIB_F32         *pX,
                                             FFTLIB_F32         *pW,
                                             FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec2_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                       FFTLIB_F32         *pX,
                                                       FFTLIB_F32         *pW,
                                                       FFTLIB_F32         *pY)
{
   uint32_t         k;
   FFTLIB_STATUS    status = FFTLIB_SUCCESS;
   uint32_t         numPoints;
   uint32_t         numPointsPerDft;
   uint32_t         seCnt1, seCnt2, seCnt3;
   uint32_t         numRadix5Stages;
   uint32_t         numRadix3Stages;
   uint32_t         numRadix4Stages;
   uint32_t         numRadix2Stages;
   __SE_TEMPLATE_v1 se0_param;
   __SE_TEMPLATE_v1 se1_param;
   __SA_TEMPLATE_v1 sa0_param;
   __SA_TEMPLATE_v1 sa1_param;
   __SA_TEMPLATE_v1 sa2_param;

   cfloat *restrict pSrc;
   cfloat *restrict pDst;
   cfloat *restrict pWLocal;

   FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs = (FFTLIB_ifft1d_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t                                  *pBlock       = pKerPrivArgs->bufPblock;

   {
      numPoints       = pKerPrivArgs->numPoints;
      numPointsPerDft = numPoints;

      float          scale    = pKerPrivArgs->scale;
      c7x::float_vec scaleVec = __vload_dup(&scale);

#if defined(_HOST_BUILD)
      c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
      c7x::ulong_vec xorVec = (0x0000000080000000U);
#endif

      ifft_i32fc_o32fc_conjugate_exec_ci((void *) pX, xorVec, numPoints, pBlock);

      /* Retrieve stage counts */

      numRadix5Stages        = pKerPrivArgs->numRadix5Stages;
      numRadix3Stages        = pKerPrivArgs->numRadix3Stages;
      numRadix4Stages        = pKerPrivArgs->numRadix4Stages;
      numRadix2Stages        = pKerPrivArgs->numRadix2Stages;
      uint32_t pureRadix5    = pKerPrivArgs->pureRadix5;
      uint32_t pureRadix3    = pKerPrivArgs->pureRadix3;

      uint32_t r5Sa2IterCnt = pKerPrivArgs->r5Sa2IterCnt;
      uint32_t r3Sa1IterCnt = pKerPrivArgs->r3Sa1IterCnt;

      pWLocal = (cfloat *) pW;

      /* Execute Radix-5 stages */
      if (numRadix5Stages > 0) {
         CV vecIn0, vecIn1, vecIn2, vecIn3, vecIn4;
         CV vecSum0, vecSum1, vecSum2, vecSum3, vecSum4;
         CV vectw1, vectw2, vectw3, vectw4;
         CV vecSum14, vecDiff14, vecSum23, vecDiff23, vecEven14, vecEven23, vecOdd14, vecOdd23;

         V vecDfttw1 = (V) DFTTW1;
         V vecDfttw2 = (V) DFTTW2;
         V vecDfttw3 = (V) DFTTW3;
         V vecDfttw4 = (V) DFTTW4;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX5_PARAM_OFFSET));
         se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX5_TWID_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_RADIX5_PARAM_OFFSET));

         pSrc = (cfloat *) pX;
         pDst = (cfloat *) pY;

         seCnt1 = numPointsPerDft / 5;
         seCnt2 = (seCnt1 + 3) / 4;
         seCnt3 = 1;

         /* Execute numRadix5Stages - 1 */
         for (uint32_t r5 = 0; r5 < numRadix5Stages - 1; r5++) {
            se0_param.DIM1          = seCnt1;
            se0_param.ICNT2         = seCnt2;
            se0_param.ICNT3         = seCnt3;
            se0_param.DIM3          = numPointsPerDft;
            se0_param.DECDIM1_WIDTH = seCnt1;

            __SE0_OPEN(pSrc, se0_param);

            se1_param.DIM1          = seCnt1;
            se1_param.ICNT2         = seCnt2;
            se1_param.ICNT3         = seCnt3;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = seCnt2 * seCnt3;

            /* 24 + trip_cnt * 10 */
            for (k = 0; k < loopCnt; k++) {
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();
               vecIn3 = c7x::strm_eng<0, CV>::get_adv();
               vecIn4 = c7x::strm_eng<0, CV>::get_adv();

               vectw1 = c7x::strm_eng<1, CV>::get_adv();
               vectw2 = c7x::strm_eng<1, CV>::get_adv();
               vectw3 = c7x::strm_eng<1, CV>::get_adv();
               vectw4 = c7x::strm_eng<1, CV>::get_adv();

               vecSum14  = vecIn1 + vecIn4;
               vecDiff14 = vecIn1 - vecIn4;
               vecSum23  = vecIn2 + vecIn3;
               vecDiff23 = vecIn2 - vecIn3;

               vecSum0 = vecIn0 + vecSum14 + vecSum23;

               vecEven14 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw1 + c7x::reinterpret<V>(vecSum23) * vecDfttw2);
               vecEven23 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw2 + c7x::reinterpret<V>(vecSum23) * vecDfttw1);
               vecOdd14  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw3 + c7x::reinterpret<V>(vecDiff23) * vecDfttw4));
               vecOdd23  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw4 - c7x::reinterpret<V>(vecDiff23) * vecDfttw3));

               vecSum1 = vecEven14 - vecOdd14;
               vecSum2 = vecEven23 - vecOdd23;
               vecSum3 = vecEven23 + vecOdd23;
               vecSum4 = vecEven14 + vecOdd14;

               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum0);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum1 * vectw1);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum2 * vectw2);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum3 * vectw3);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum4 * vectw4);
            }
            numPointsPerDft /= 5U;
            pWLocal += numPointsPerDft * 4;
            seCnt1 /= 5;
            seCnt2 = (seCnt1 + 3) / 4;
            seCnt3 *= 5;

            __SE0_CLOSE();
            __SE1_CLOSE();
            __SA0_CLOSE();
         }

         /* Last stage of the Radix-5 for mixed radix */
         if (pureRadix5 == 0) {
            se0_param.DIM1          = seCnt1;
            se0_param.ICNT2         = seCnt2;
            se0_param.ICNT3         = seCnt3;
            se0_param.DIM3          = numPointsPerDft;
            se0_param.DECDIM1_WIDTH = seCnt1;

            __SE0_OPEN(pSrc, se0_param);

            se1_param.DIM1          = seCnt1;
            se1_param.ICNT2         = seCnt2;
            se1_param.ICNT3         = seCnt3;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = seCnt2 * seCnt3;

            /* 24 + trip_cnt * 10 */
            for (k = 0; k < loopCnt; k++) {
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();
               vecIn3 = c7x::strm_eng<0, CV>::get_adv();
               vecIn4 = c7x::strm_eng<0, CV>::get_adv();

               vectw1 = c7x::strm_eng<1, CV>::get_adv();
               vectw2 = c7x::strm_eng<1, CV>::get_adv();
               vectw3 = c7x::strm_eng<1, CV>::get_adv();
               vectw4 = c7x::strm_eng<1, CV>::get_adv();

               vecSum14  = vecIn1 + vecIn4;
               vecDiff14 = vecIn1 - vecIn4;
               vecSum23  = vecIn2 + vecIn3;
               vecDiff23 = vecIn2 - vecIn3;

               vecSum0 = vecIn0 + vecSum14 + vecSum23;

               vecEven14 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw1 + c7x::reinterpret<V>(vecSum23) * vecDfttw2);
               vecEven23 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw2 + c7x::reinterpret<V>(vecSum23) * vecDfttw1);
               vecOdd14  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw3 + c7x::reinterpret<V>(vecDiff23) * vecDfttw4));
               vecOdd23  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw4 - c7x::reinterpret<V>(vecDiff23) * vecDfttw3));

               vecSum1 = vecEven14 - vecOdd14;
               vecSum2 = vecEven23 - vecOdd23;
               vecSum3 = vecEven23 + vecOdd23;
               vecSum4 = vecEven14 + vecOdd14;

               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, vecSum0);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, vecSum1 * vectw1);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, vecSum2 * vectw2);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, vecSum3 * vectw3);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, vecSum4 * vectw4);
            }
            numPointsPerDft /= 5U;
            pWLocal += numPointsPerDft * 4;
            seCnt1 /= 5;
            seCnt2 = (seCnt1 + 3) / 4;
            seCnt3 *= 5;

            __SE0_CLOSE();
            __SE1_CLOSE();
            __SA0_CLOSE();
         }
         else {
            /* Last stage of the Radix-5 + digit Reversal*/
            if (numPoints != 5) {
               se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET));
               se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_RADIX5_REORDER_PARAM_OFFSET));
               sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET));
               sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX5_REORDER_PARAM_OFFSET));
               sa2_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET));

               uint32_t loopCnt = (numPoints / 25) / r5Sa2IterCnt;

               __SE0_OPEN(pSrc, se0_param);
               __SA2_OPEN(sa2_param);

               for (uint32_t iterSa2 = 0; iterSa2 < r5Sa2IterCnt; iterSa2++) {
                  cfloat *pDstLocal = c7x::strm_agen<2, cfloat>::get_adv(pDst);
                  __SA0_OPEN(sa0_param);

                  /* 22 + trip_cnt * 10 */
                  for (k = 0; k < loopCnt; k++) {
                     vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                     vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                     vecIn2 = c7x::strm_eng<0, CV>::get_adv();
                     vecIn3 = c7x::strm_eng<0, CV>::get_adv();
                     vecIn4 = c7x::strm_eng<0, CV>::get_adv();

                     vecSum14  = vecIn1 + vecIn4;
                     vecDiff14 = vecIn1 - vecIn4;
                     vecSum23  = vecIn2 + vecIn3;
                     vecDiff23 = vecIn2 - vecIn3;

                     vecSum0 = vecIn0 + vecSum14 + vecSum23;

                     vecEven14 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw1 + c7x::reinterpret<V>(vecSum23) * vecDfttw2);
                     vecEven23 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw2 + c7x::reinterpret<V>(vecSum23) * vecDfttw1);
                     vecOdd14  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw3 + c7x::reinterpret<V>(vecDiff23) * vecDfttw4));
                     vecOdd23  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw4 - c7x::reinterpret<V>(vecDiff23) * vecDfttw3));

                     vecSum1 = vecEven14 - vecOdd14;
                     vecSum2 = vecEven23 - vecOdd23;
                     vecSum3 = vecEven23 + vecOdd23;
                     vecSum4 = vecEven14 + vecOdd14;

                     __vpred tmp;
                     CVP     addr;
                     tmp  = c7x::strm_agen<0, CV>::get_vpred();
                     addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<0, CV>::get_vpred();
                     addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<0, CV>::get_vpred();
                     addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<0, CV>::get_vpred();
                     addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum3, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<0, CV>::get_vpred();
                     addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum4, scaleVec, xorVec));
                  }
                  __SA0_CLOSE();
               }
               __SA2_CLOSE();
               __SE0_CLOSE();

               cfloat *pDst1 = pDst + 4;

               __SE1_OPEN(pSrc + (numPoints / 5) * 4, se1_param);
               __SA2_OPEN(sa2_param);

               for (uint32_t iterSa2 = 0; iterSa2 < r5Sa2IterCnt; iterSa2++) {
                  cfloat *pDstLocal1 = c7x::strm_agen<2, cfloat>::get_adv(pDst1);
                  __SA1_OPEN(sa1_param);

                  /* 22 + trip_cnt * 10 */
                  for (k = 0; k < loopCnt; k++) {
                     vecIn0 = c7x::strm_eng<1, CV>::get_adv();
                     vecIn1 = c7x::strm_eng<1, CV>::get_adv();
                     vecIn2 = c7x::strm_eng<1, CV>::get_adv();
                     vecIn3 = c7x::strm_eng<1, CV>::get_adv();
                     vecIn4 = c7x::strm_eng<1, CV>::get_adv();

                     vecSum14  = vecIn1 + vecIn4;
                     vecDiff14 = vecIn1 - vecIn4;
                     vecSum23  = vecIn2 + vecIn3;
                     vecDiff23 = vecIn2 - vecIn3;

                     vecSum0 = vecIn0 + vecSum14 + vecSum23;

                     vecEven14 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw1 + c7x::reinterpret<V>(vecSum23) * vecDfttw2);
                     vecEven23 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw2 + c7x::reinterpret<V>(vecSum23) * vecDfttw1);
                     vecOdd14  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw3 + c7x::reinterpret<V>(vecDiff23) * vecDfttw4));
                     vecOdd23  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw4 - c7x::reinterpret<V>(vecDiff23) * vecDfttw3));

                     vecSum1 = vecEven14 - vecOdd14;
                     vecSum2 = vecEven23 - vecOdd23;
                     vecSum3 = vecEven23 + vecOdd23;
                     vecSum4 = vecEven14 + vecOdd14;

                     __vpred tmp;
                     CVP     addr;
                     tmp  = c7x::strm_agen<1, CV>::get_vpred();
                     addr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<1, CV>::get_vpred();
                     addr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<1, CV>::get_vpred();
                     addr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<1, CV>::get_vpred();
                     addr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum3, scaleVec, xorVec));

                     tmp  = c7x::strm_agen<1, CV>::get_vpred();
                     addr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
                     __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum4, scaleVec, xorVec));
                  }
                  __SA1_CLOSE();
               }
               __SA2_CLOSE();
               __SE1_CLOSE();
            }
            else {
               /* pureRadix5 with numPoints as 5*/
               se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET));
               sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET));

               __SE0_OPEN(pSrc, se0_param);
               __SA0_OPEN(sa0_param);

               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();
               vecIn3 = c7x::strm_eng<0, CV>::get_adv();
               vecIn4 = c7x::strm_eng<0, CV>::get_adv();

               vecSum14  = vecIn1 + vecIn4;
               vecDiff14 = vecIn1 - vecIn4;
               vecSum23  = vecIn2 + vecIn3;
               vecDiff23 = vecIn2 - vecIn3;

               vecSum0 = vecIn0 + vecSum14 + vecSum23;

               vecEven14 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw1 + c7x::reinterpret<V>(vecSum23) * vecDfttw2);
               vecEven23 = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum14) * vecDfttw2 + c7x::reinterpret<V>(vecSum23) * vecDfttw1);
               vecOdd14  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw3 + c7x::reinterpret<V>(vecDiff23) * vecDfttw4));
               vecOdd23  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff14) * vecDfttw4 - c7x::reinterpret<V>(vecDiff23) * vecDfttw3));

               vecSum1 = vecEven14 - vecOdd14;
               vecSum2 = vecEven23 - vecOdd23;
               vecSum3 = vecEven23 + vecOdd23;
               vecSum4 = vecEven14 + vecOdd14;

               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum3, scaleVec, xorVec));

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDst);
               __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum4, scaleVec, xorVec));

               __SE0_CLOSE();
               __SA0_CLOSE();
            }
         }
      }
      if (numRadix3Stages > 0) {
         CV vecIn0, vecIn1, vecIn2;
         CV vecSum0, vecSum1, vecSum2;
         CV vectw1, vectw2;
         CV vecSum12, vecDiff12, vecEven, vecOdd;

         V vecDfttw1 = (V) RADIX3_DFTTW1;
         V vecDfttw2 = (V) RADIX3_DFTTW2;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX3_PARAM_OFFSET));
         se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX3_TWID_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_RADIX3_PARAM_OFFSET));

         pSrc = (numRadix5Stages > 0) ? (cfloat *) pY : (cfloat *) pX;
         pDst = ((numRadix5Stages > 0) && ((numRadix4Stages > 0) || (numRadix2Stages > 0))) ? (cfloat *) pX : (cfloat *) pY;

         seCnt1 = numPointsPerDft / 3;
         seCnt2 = (seCnt1 + 3) / 4;
         seCnt3 = numPoints / numPointsPerDft;

         /* Execute numRadix3Stages - 1 */
         for (uint32_t r3 = 0; r3 < numRadix3Stages - 1; r3++) {
            se0_param.DIM1          = seCnt1;
            se0_param.ICNT2         = seCnt2;
            se0_param.ICNT3         = seCnt3;
            se0_param.DIM3          = numPointsPerDft;
            se0_param.DECDIM1_WIDTH = seCnt1;

            __SE0_OPEN(pSrc, se0_param);

            se1_param.DIM1          = seCnt1;
            se1_param.ICNT2         = seCnt2;
            se1_param.ICNT3         = seCnt3;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = ((seCnt2 * seCnt3) + 2) / 3;

            /* 20 + trip_cnt * 12 */
            for (k = 0; k < loopCnt; k++) {
               /* unroll 1 */
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();

               vectw1 = c7x::strm_eng<1, CV>::get_adv();
               vectw2 = c7x::strm_eng<1, CV>::get_adv();

               vecSum12  = vecIn1 + vecIn2;
               vecDiff12 = vecIn1 - vecIn2;

               vecSum0 = vecIn0 + vecSum12;

               vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
               vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

               vecSum1 = vecEven - vecOdd;
               vecSum2 = vecEven + vecOdd;

               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum0);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum1 * vectw1);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum2 * vectw2);

               /* unroll 2 */
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();

               vectw1 = c7x::strm_eng<1, CV>::get_adv();
               vectw2 = c7x::strm_eng<1, CV>::get_adv();

               vecSum12  = vecIn1 + vecIn2;
               vecDiff12 = vecIn1 - vecIn2;

               vecSum0 = vecIn0 + vecSum12;

               vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
               vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

               vecSum1 = vecEven - vecOdd;
               vecSum2 = vecEven + vecOdd;

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum0);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum1 * vectw1);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum2 * vectw2);

               /* unroll 3 */
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<0, CV>::get_adv();
               vecIn2 = c7x::strm_eng<0, CV>::get_adv();

               vectw1 = c7x::strm_eng<1, CV>::get_adv();
               vectw2 = c7x::strm_eng<1, CV>::get_adv();

               vecSum12  = vecIn1 + vecIn2;
               vecDiff12 = vecIn1 - vecIn2;

               vecSum0 = vecIn0 + vecSum12;

               vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
               vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

               vecSum1 = vecEven - vecOdd;
               vecSum2 = vecEven + vecOdd;

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum0);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum1 * vectw1);

               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
               __vstore_pred(tmp, addr, vecSum2 * vectw2);
            }
            numPointsPerDft /= 3U;
            pWLocal += numPointsPerDft * 2;
            seCnt1 /= 3;
            seCnt2 = (seCnt1 + 3) / 4;
            seCnt3 *= 3;

            __SE0_CLOSE();
            __SE1_CLOSE();
            __SA0_CLOSE();
         }

         /* Last stage of the Radix-3 for mixed radix */
         if (pureRadix3 == 0) {
            se0_param.DIM1          = seCnt1;
            se0_param.ICNT2         = seCnt2;
            se0_param.ICNT3         = seCnt3;
            se0_param.DIM3          = numPointsPerDft;
            se0_param.DECDIM1_WIDTH = seCnt1;

            __SE0_OPEN(pSrc, se0_param);

            se1_param.DIM1          = seCnt1;
            se1_param.ICNT2         = seCnt2;
            se1_param.ICNT3         = seCnt3;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = ((seCnt2 * seCnt3) + 2) / 3;

            if(numRadix4Stages == 0 && numRadix2Stages == 0)
            {
               /* 25 + trip_cnt * 12 */
               for (k = 0; k < loopCnt; k++) {
                  /* unroll 1 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  __vpred tmp;
                  CVP     addr;
                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));

                  /* unroll 2 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));

                  /* unroll 3 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));
               }
            }
            else
            {
               /* 20 + trip_cnt * 12 */
               for (k = 0; k < loopCnt; k++) {
                  /* unroll 1 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  __vpred tmp;
                  CVP     addr;
                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum0);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum1 * vectw1);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum2 * vectw2);

                  /* unroll 2 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum0);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum1 * vectw1);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum2 * vectw2);

                  /* unroll 3 */
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vectw1 = c7x::strm_eng<1, CV>::get_adv();
                  vectw2 = c7x::strm_eng<1, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum0);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum1 * vectw1);

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDst);
                  __vstore_pred(tmp, addr, vecSum2 * vectw2);
               }

               numPointsPerDft /= 3U;
               pWLocal += numPointsPerDft * 2;
               seCnt1 /= 3;
               seCnt2 = (seCnt1 + 3) / 4;
               seCnt3 *= 3;

               __SE0_CLOSE();
               __SE1_CLOSE();
               __SA0_CLOSE();
            }
         }
         else {
            /* Last stage of the Radix-3 + digit Reversal*/
            se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET));
            sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET));
            sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET));

            uint32_t loopCnt = ((numPoints + 8) / 9) / r3Sa1IterCnt;

            __SE0_OPEN(pSrc, se0_param);
            __SA1_OPEN(sa1_param);

            for (uint32_t iterSa1 = 0; iterSa1 < r3Sa1IterCnt; iterSa1++) {
               cfloat *pDstLocal = c7x::strm_agen<1, cfloat>::get_adv(pDst);
               __SA0_OPEN(sa0_param);

               /* 19 + trip_cnt * 4 */
               for (k = 0; k < loopCnt; k++) {
                  vecIn0 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn1 = c7x::strm_eng<0, CV>::get_adv();
                  vecIn2 = c7x::strm_eng<0, CV>::get_adv();

                  vecSum12  = vecIn1 + vecIn2;
                  vecDiff12 = vecIn1 - vecIn2;

                  vecSum0 = vecIn0 + vecSum12;

                  vecEven = vecIn0 + c7x::reinterpret<CV>(c7x::reinterpret<V>(vecSum12) * vecDfttw1);
                  vecOdd  = __vcrot90sp_vv(c7x::reinterpret<CV>(c7x::reinterpret<V>(vecDiff12) * vecDfttw2));

                  vecSum1 = vecEven - vecOdd;
                  vecSum2 = vecEven + vecOdd;

                  __vpred tmp;
                  CVP     addr;
                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum0, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum1, scaleVec, xorVec));

                  tmp  = c7x::strm_agen<0, CV>::get_vpred();
                  addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
                  __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(vecSum2, scaleVec, xorVec));
               }
               __SA0_CLOSE();
            }
            __SA1_CLOSE();
            __SE0_CLOSE();
         }
      }

      /* Execute Radix-4 / Radix-2 stages */
      if (numRadix4Stages > 0 || numRadix2Stages > 0) {

         if(numPointsPerDft >= 32){
            pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
            pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;
            FFTLIB_ifft1d_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if(numPointsPerDft == 16){
            pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
            pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;
            FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec16_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if(numPointsPerDft == 8){
            pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
            pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;
            FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec8_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if(numPointsPerDft == 4){
            pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
            pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;
            FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec4_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if(numPointsPerDft == 2){
            pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
            pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;
            FFTLIB_ifft1d_i32fc_c32fc_o32fc_exec2_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
      }
      /* Digit Reversal for Radix-3 */
      if (numRadix3Stages > 0 && pureRadix3 == 0) {

         pSrc = (numRadix5Stages > 0) ? (cfloat *) pY : (cfloat *) pX;
         pDst = (numRadix5Stages > 0) ? (cfloat *) pX : (cfloat *) pY; 

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET));
         sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET));

         uint32_t loopCnt = (numPoints / 3) / r3Sa1IterCnt;

         __SE0_OPEN(pSrc, se0_param);
         __SA1_OPEN(sa1_param);

         for (uint32_t iterSa1 = 0; iterSa1 < r3Sa1IterCnt; iterSa1++) {
            cfloat *pDstLocal = c7x::strm_agen<1, cfloat>::get_adv(pDst);
            __SA0_OPEN(sa0_param);

            CV      vecIn;

            /* 1 + trip_cnt * 1 */
            for (uint32_t i = 0; i < loopCnt; i++) {
               vecIn = c7x::strm_eng<0, CV>::get_adv();
            
               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
               __vstore_pred(tmp, addr, vecIn);
            }
            __SA0_CLOSE();
         }
         __SA1_CLOSE();
         __SE0_CLOSE();
      }

      /* Digit Reversal for Radix-5 */
      if (numRadix5Stages > 0 && pureRadix5 == 0) {
         pSrc = (cfloat *) pX;
         pDst = (cfloat *) pY;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET));
         se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE1_RADIX5_REORDER_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET));
         sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX5_REORDER_PARAM_OFFSET));
         sa2_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET));

         uint32_t loopCnt = (numPoints / 5) / r5Sa2IterCnt;

         CV      vecIn0;
         CV      vecIn1;

         __SE0_OPEN(pSrc, se0_param);
         __SE1_OPEN(pSrc + (numPoints / 5) * 4, se1_param);
         __SA2_OPEN(sa2_param);

         for (uint32_t iterSa2 = 0; iterSa2 < r5Sa2IterCnt; iterSa2++) {
            cfloat  *pDstLocal    = c7x::strm_agen<2, cfloat>::get_adv(pDst);
            cfloat  *pDstLocal1   = pDstLocal + 4;
            __SA0_OPEN(sa0_param);
            __SA1_OPEN(sa1_param);

            /* 1 + trip_cnt * 2 */
            for (uint32_t i = 0; i < loopCnt; i++) {
               vecIn0 = c7x::strm_eng<0, CV>::get_adv();
               vecIn1 = c7x::strm_eng<1, CV>::get_adv();

               __vpred tmp;
               CVP     addr;
               tmp  = c7x::strm_agen<0, CV>::get_vpred();
               addr = c7x::strm_agen<0, CV>::get_adv(pDstLocal);
               __vstore_pred(tmp, addr, vecIn0);

               __vpred ftmp;
               CVP     faddr;
               ftmp  = c7x::strm_agen<1, CV>::get_vpred();
               faddr = c7x::strm_agen<1, CV>::get_adv(pDstLocal1);
               __vstore_pred(ftmp, faddr, vecIn1);
            }
            __SA0_CLOSE();
            __SA1_CLOSE();
         }
         __SA2_CLOSE();
         __SE0_CLOSE();
         __SE1_CLOSE();
      }
   }
   return (status);
}
