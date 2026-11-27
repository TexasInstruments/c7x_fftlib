// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#include "../../../common/FFTLIB_permute.h"
#include "../FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_priv.h"

#define TRACE_ON (0)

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

// CODE_SECTION(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc, ".text:optimized")
// CODE_SECTION(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_core, ".text:optimized")
// CODE_SECTION(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_checkParams,
// ".text:optimized")

#define SE_PARAM_BASE (0x0000)
#define SE_RADIX5_PARAM_OFFSET (SE_PARAM_BASE)
#define SE_RADIX5_TWID_PARAM_OFFSET (SE_RADIX5_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE0_RADIX5_REORDER_PARAM_OFFSET (SE_RADIX5_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
/* SA params for radix-5 */
#define SA_RADIX5_PARAM_OFFSET (SE0_RADIX5_REORDER_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_RADIX5_REORDER_PARAM_OFFSET (SA_RADIX5_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA2_RADIX5_REORDER_PARAM_OFFSET (SA0_RADIX5_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
/* SE params for radix-3 */
#define SE_RADIX3_PARAM_OFFSET (SA2_RADIX5_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_RADIX3_TWID_PARAM_OFFSET (SE_RADIX3_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE0_RADIX3_REORDER_PARAM_OFFSET (SE_RADIX3_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
/* SA params for radix-3 */
#define SA_RADIX3_PARAM_OFFSET (SE0_RADIX3_REORDER_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA0_RADIX3_REORDER_PARAM_OFFSET (SA_RADIX3_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA1_RADIX3_REORDER_PARAM_OFFSET (SA0_RADIX3_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
/* SE / SA params for radix-4 / radix-2 */
#define SE_LOOP1_PARAM_OFFSET (SA1_RADIX3_REORDER_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_LOOP2_PARAM_OFFSET (SE_LOOP1_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP3_PARAM_OFFSET (SE_LOOP2_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP4_PARAM_OFFSET (SE_LOOP3_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP5_PARAM_OFFSET (SE_LOOP4_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP6_PARAM_OFFSET (SE_LOOP5_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_LOOP7_PARAM_OFFSET (SE_LOOP6_PARAM_OFFSET + SE_PARAM_SIZE)
#define SE_TWID_PARAM_OFFSET (SE_LOOP7_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA_LOOP1_PARAM_OFFSET (SE_TWID_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA_LOOP2_PARAM_OFFSET (SA_LOOP1_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA_LOOP3_PARAM_OFFSET (SA_LOOP2_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA_LOOP4_PARAM_OFFSET (SA_LOOP3_PARAM_OFFSET + SA_PARAM_SIZE)
#define SA_LOOP6_PARAM_OFFSET (SA_LOOP4_PARAM_OFFSET + SA_PARAM_SIZE)
#define SE_CONJ_LOOP_PARAM_OFFSET (SA_LOOP6_PARAM_OFFSET + SE_PARAM_SIZE)
#define SA_CONJ_LOOP_PARAM_OFFSET (SE_CONJ_LOOP_PARAM_OFFSET + SE_PARAM_SIZE)
/* Template for the numPoints == 32 path */
#define SE_32PT_16PT_LOOP2_PARAM_OFFSET (SA_CONJ_LOOP_PARAM_OFFSET + SA_PARAM_SIZE)

void ifft_i32fc_o32fc_conjugate_init_ci(void *pX, uint32_t size, void *pBlock)
{
   __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();
   /* cfloat *restrict pSrc   = (cfloat *) pX; */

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
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_init_ci(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerInitArgs->numPoints;
   uint32_t numChannels = pKerInitArgs->numChannels;

   {
      uint32_t         numPointsPerDft;
      uint32_t         seCnt1, seCnt2, seCnt3, seCnt4;
      uint32_t         seCnt6, seCnt7, seCnt8, seCnt9, seCnt10;
      uint32_t         seCnt11;
      __SE_TEMPLATE_v1 se0_param;
      __SE_TEMPLATE_v1 se1_param;
      __SA_TEMPLATE_v1 sa0_param;

      uint32_t bitRevChannels = pKerPrivArgs->numBitRevGrps;
      uint32_t bitRevPoints   = pKerPrivArgs->bitRevPoints;

      numPointsPerDft = numPoints;
      seCnt1          = numPoints >> 2;
      seCnt2          = numPoints >> 5;
      seCnt3          = 1;
      seCnt4          = bitRevPoints >> 3;
      seCnt6          = seCnt3 * numChannels;
      seCnt7          = (numPoints * numChannels >> 5) > 1 ? numPoints * numChannels >> 5 : 1;
      seCnt8          = numPoints * numChannels;
      seCnt9          = (numPoints * numChannels > 32) ? numPoints * numChannels : 32;
      seCnt10         = (numPoints * numChannels >> 6) > 1 ? numPoints * numChannels >> 6 : 1;
      seCnt11         = (numPoints * numChannels > 64) ? numPoints * numChannels : 64;

      /* Init conjugate for IFFT */
      ifft_i32fc_o32fc_conjugate_init_ci(NULL, (numPointsPerDft * numChannels), pBlock);

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = 8; /* 8-point vectors processed in one shot  */
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = seCnt1 << 1; /* Quarters fetched in order 0, N/2, N/4, 3N/4 */
      se0_param.ICNT2 = 2;
      se0_param.DIM2  = seCnt1;
      se0_param.ICNT3 = seCnt2; /* Number of 8-point fetches within each  */
      se0_param.DIM3  = 8;      /* quarter                                */
      se0_param.ICNT4 = seCnt6; /* Number of DFT's for all channels  */
      se0_param.DIM4  = numPointsPerDft;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_5D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP1_PARAM_OFFSET)) = se0_param;

      se1_param       = __gen_SE_TEMPLATE_v1();
      se1_param.ICNT0 = 8; /* 8-point vectors processed in one shot  */
      se1_param.ICNT1 = 3;
      se1_param.DIM1  = seCnt1; /* Twiddle factors for x1, x2 and x3      */
      se1_param.ICNT2 = seCnt2; /* Number of 8-point fetches within each  */
      se1_param.DIM2  = 8;      /* quarter                                */
      se1_param.ICNT3 = seCnt6; /* Number of DFT's for all channels       */
      se1_param.DIM3  = 0;

      se1_param.ELETYPE                                                   = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se1_param.VECLEN                                                    = c7x::se_veclen<c7x::cfloat_vec>::value;
      se1_param.DIMFMT                                                    = __SE_DIMFMT_4D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TWID_PARAM_OFFSET)) = se1_param;

      sa0_param       = __gen_SA_TEMPLATE_v1();
      sa0_param.ICNT0 = 8;
      sa0_param.ICNT1 = 4;
      sa0_param.DIM1  = seCnt1; /* Save to each of the 4 quarters         */
      sa0_param.ICNT2 = seCnt2; /* Number of 8-point stores within each   */
      sa0_param.DIM2  = 8;      /* quarter                                */
      sa0_param.ICNT3 = seCnt6;
      sa0_param.DIM3  = numPointsPerDft; /* Number of DFT's for all channels */

      sa0_param.VECLEN                                                     = c7x::sa_veclen<c7x::cfloat_vec>::value;
      sa0_param.DIMFMT                                                     = __SA_DIMFMT_4D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP1_PARAM_OFFSET)) = sa0_param;

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = 8; /* Fetch first two quarters               */
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = 16; /* Process two 16-point DFTs in one shot  */
      se0_param.ICNT2 = seCnt7;
      se0_param.DIM2  = 32;

      se0_param.ELETYPE   = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.TRANSPOSE = __SE_TRANSPOSE_256BIT; /* Using 256BIT transpose required  */
                                                   /* 16-byte alignment on pX          */
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP2_PARAM_OFFSET)) = se0_param;

      sa0_param       = __gen_SA_TEMPLATE_v1();
      sa0_param.ICNT0 = seCnt8; /* Input buffer must be at least 32
                                 * elements long even though
                                 * numPoints*numChannels = 16             */

      sa0_param.VECLEN                                                     = c7x::sa_veclen<c7x::cfloat_vec>::value;
      sa0_param.DIMFMT                                                     = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP2_PARAM_OFFSET)) = sa0_param;

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = seCnt8;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_1D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET)) = se0_param;

      sa0_param       = __gen_SA_TEMPLATE_v1();
      sa0_param.ICNT0 = seCnt8;

      sa0_param.VECLEN                                                     = c7x::sa_veclen<c7x::cfloat_vec>::value;
      sa0_param.DIMFMT                                                     = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET)) = sa0_param;

      /* The following SE configuration may cause sub-optimal
       * tile in SE because second row of tile starts in the
       * middle of first row                                  */
      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = 4;
      se0_param.ICNT1 = 8;
      se0_param.DIM1  = 4;
      se0_param.ICNT2 = seCnt7;
      se0_param.DIM2  = 32;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.TRANSPOSE                                                  = __SE_TRANSPOSE_64BIT;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP4_PARAM_OFFSET)) = se0_param;

      sa0_param       = __gen_SA_TEMPLATE_v1();
      sa0_param.ICNT0 = seCnt9; /* Input buffer must be at least 32
                                 * elements long even though
                                 * numPoints*numChannels = 16             */

      sa0_param.VECLEN                                                     = c7x::sa_veclen<c7x::cfloat_vec>::value;
      sa0_param.DIMFMT                                                     = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP4_PARAM_OFFSET)) = sa0_param;

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = seCnt4; /* Fetch consecutive four points for DFT  */
      se0_param.ICNT1 = 8;
      se0_param.DIM1 =
          /* Fetch 8 points separated by            */ seCnt4; /* (numPoints >>
                                                                  3). This fetch
                                                                  pattern   */
      /* can be used for bit reversal           */
      se0_param.ICNT2 = bitRevChannels;
      se0_param.DIM2  = bitRevPoints;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
      se0_param.TRANSPOSE                                                  = __SE_TRANSPOSE_64BIT;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP5_PARAM_OFFSET)) = se0_param;

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = 8;
      se0_param.ICNT1 = 8;
      se0_param.DIM1  = 8;
      se0_param.ICNT2 = seCnt10;
      se0_param.DIM2  = 64;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_SWAP;
      se0_param.TRANSPOSE                                                  = __SE_TRANSPOSE_64BIT;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP6_PARAM_OFFSET)) = se0_param;

      sa0_param       = __gen_SA_TEMPLATE_v1();
      sa0_param.ICNT0 = seCnt11; /* Input buffer must be at least 64
                                  * elements long even though
                                  * numPoints*numChannels = 32             */

      sa0_param.VECLEN                                                     = c7x::sa_veclen<c7x::cfloat_vec>::value;
      sa0_param.DIMFMT                                                     = __SA_DIMFMT_1D;
      *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP6_PARAM_OFFSET)) = sa0_param;

      se0_param       = __gen_SE_TEMPLATE_v1();
      se0_param.ICNT0 = seCnt4;
      se0_param.ICNT1 = 8;
      se0_param.DIM1 =
          /* Fetch 8 points separated by            */ seCnt4; /* (numPoints >>
                                                                  3). This fetch
                                                                  pattern   */
      /* can be used for bit reversal           */
      se0_param.ICNT2 = bitRevChannels;
      se0_param.DIM2  = bitRevPoints;

      se0_param.ELETYPE                                                    = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
      se0_param.TRANSPOSE                                                  = __SE_TRANSPOSE_64BIT;
      se0_param.VECLEN                                                     = c7x::se_veclen<c7x::cfloat_vec>::value;
      se0_param.DIMFMT                                                     = __SE_DIMFMT_3D;
      *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP7_PARAM_OFFSET)) = se0_param;

      if (bitRevPoints == 16U) {
         se0_param           = __gen_SE_TEMPLATE_v1();
         se0_param.ICNT0     = 4;
         se0_param.ICNT1     = 4;
         se0_param.DIM1      = 4;
         se0_param.ICNT2     = (numPoints * numChannels) >> 4;
         se0_param.DIM2      = 16;
         se0_param.ELETYPE   = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.TRANSPOSE = __SE_TRANSPOSE_128BIT;
         se0_param.VECLEN    = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT    = __SE_DIMFMT_3D;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_32PT_16PT_LOOP2_PARAM_OFFSET)) = se0_param;
      }
      else {
         se0_param        = __gen_SE_TEMPLATE_v1();
         se0_param.ICNT0  = 4;
         se0_param.ICNT1  = 4;
         se0_param.DIM1   = 8;
         se0_param.ICNT2  = bitRevChannels;
         se0_param.DIM2   = bitRevPoints;
         se0_param.ELEDUP = __SE_ELEDUP_2X;

         se0_param.ELETYPE   = __SE_ELETYPE_32BIT_CMPLX_NOSWAP;
         se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;
         se0_param.VECLEN    = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT    = __SE_DIMFMT_3D;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_32PT_16PT_LOOP2_PARAM_OFFSET)) = se0_param;
      }
   }
   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_init_ci(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs)
{
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerInitArgs->numPoints;
   uint32_t numChannels = pKerInitArgs->numChannels;

   {
      uint32_t         numPointsPerDft;
      __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
      __SE_TEMPLATE_v1 se1_param = __gen_SE_TEMPLATE_v1();
      __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();

      numPointsPerDft          = numPoints;
      uint32_t numRadix5Stages = pKerPrivArgs->numRadix5Stages;
      uint32_t numRadix3Stages = pKerPrivArgs->numRadix3Stages;
      uint32_t numRadix4Stages = pKerPrivArgs->numRadix4Stages;
      uint32_t numRadix2Stages = pKerPrivArgs->numRadix2Stages;
      uint32_t elementSize     = c7x::element_count_of<c7x::cfloat_vec>::value;

      uint32_t numBitRevGrps   = 1U;
      uint32_t numDigitRevGrps = 1U;
      for (uint32_t s5 = 0U; s5 < numRadix5Stages; s5++) {
         numDigitRevGrps *= 5U;
         numBitRevGrps *= 5U;
      }
      for (uint32_t s3 = 0U; s3 < numRadix3Stages; s3++) {
         numBitRevGrps *= 3U;
      }

      uint32_t bitRevPoints      = numPoints / numBitRevGrps;
      uint32_t digitRevNumPoints = numPoints / numDigitRevGrps;

      uint32_t bitRevChannels = numChannels * numBitRevGrps;

      pKerPrivArgs->numBitRevGrps   = bitRevChannels;
      pKerPrivArgs->bitRevPoints    = bitRevPoints;
      pKerPrivArgs->pureRadix5      = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix3Stages == 0U && numRadix5Stages > 0U) ? 1U : 0U;
      pKerPrivArgs->pureRadix3      = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix5Stages == 0U && numRadix3Stages > 0U) ? 1U : 0U;

      pKerPrivArgs->r5Sa2IterCnt = 1U;
      pKerPrivArgs->r3Sa1IterCnt = 1U;

      /* Init conjugate for IFFT */
      ifft_i32fc_o32fc_conjugate_init_ci(NULL, (numPointsPerDft * numChannels), pBlock);

      if (numRadix5Stages > 0) {
         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 5;
         se0_param.DIM1  = numPoints / 5;
         se0_param.ICNT2 = numPoints / 5;
         se0_param.DIM2  = elementSize;
         se0_param.ICNT3 = numPoints / 5;
         se0_param.DIM3  = elementSize * (numPoints / 5);
         se0_param.ICNT4 = numChannels;
         se0_param.DIM4  = numPoints;

         se0_param.ELETYPE                                                     = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN                                                      = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT                                                      = __SE_DIMFMT_5D;
         se0_param.DECDIM1                                                     = __SE_DECDIM_DIM2;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX5_PARAM_OFFSET)) = se0_param;

         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 4;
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
         sa0_param.ICNT4 = numChannels;
         sa0_param.DIM4  = numPoints;

         sa0_param.VECLEN                                                      = c7x::sa_veclen<c7x::cfloat_vec>::value;
         sa0_param.DIMFMT                                                      = __SA_DIMFMT_5D;
         sa0_param.DECDIM1                                                     = __SA_DECDIM_DIM2;
         *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_RADIX5_PARAM_OFFSET)) = sa0_param;
         sa0_param.DECDIM1 = __SA_DECDIM_DIM0;

         __SA_TEMPLATE_v1 sa2_param = __gen_SA_TEMPLATE_v1();
         sa2_param.ICNT0  = 1;
         sa2_param.VECLEN = c7x::sa_veclen<cfloat>::value;
         sa2_param.DIMFMT = __SA_DIMFMT_1D;
         *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET)) = sa2_param;

         if (numPoints == 5) {
            se0_param.ICNT0 = 1;
            se0_param.ICNT1 = 5;
            se0_param.DIM1  = 1;
            se0_param.ICNT2 = numChannels;
            se0_param.DIM2  = numPoints;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_3D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET)) = se0_param;

            sa0_param.ICNT0 = 1;
            sa0_param.ICNT1 = 5;
            sa0_param.DIM1  = 1;
            sa0_param.ICNT2 = numChannels;
            sa0_param.DIM2  = numPoints;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            sa0_param.DIMFMT = __SA_DIMFMT_3D;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET)) = sa0_param;
         }
         else {
            se0_param.ICNT0     = numPoints / 5;
            se0_param.ICNT1     = 5;
            se0_param.DIM1      = numPoints / 5;
            se0_param.ICNT2     = numChannels;
            se0_param.DIM2      = numPoints;
            se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_3D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET)) = se0_param;

            se0_param.TRANSPOSE = __SE_TRANSPOSE_OFF;

            sa0_param.ICNT0    = 5;
            uint32_t dimStride = numPoints;
            sa0_param.ICNT1    = numChannels;
            sa0_param.DIM1     = numPoints;
            sa0_param.DIMFMT   = __SA_DIMFMT_2D;
            if (numRadix4Stages == 0 && numRadix2Stages == 0 && numRadix3Stages == 0) {
               if (numRadix5Stages > 1) {
                  dimStride /= 5U;
                  sa0_param.ICNT1  = 5;
                  sa0_param.DIM1   = dimStride;
                  sa0_param.ICNT2  = numChannels;
                  sa0_param.DIM2   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix5Stages > 2) {
                  dimStride /= 5U;
                  sa0_param.ICNT2  = 5;
                  sa0_param.DIM2   = dimStride;
                  sa0_param.ICNT3  = numChannels;
                  sa0_param.DIM3   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix5Stages > 3) {
                  dimStride /= 5U;
                  sa0_param.ICNT3  = 5;
                  sa0_param.DIM3   = dimStride;
                  sa0_param.ICNT4  = numChannels;
                  sa0_param.DIM4   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix5Stages > 4) {
                  dimStride /= 5U;
                  sa0_param.ICNT4  = 5;
                  sa0_param.DIM4   = dimStride;
                  sa0_param.ICNT5  = numChannels;
                  sa0_param.DIM5   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix5Stages > 5) {
                  dimStride /= 5U;
                  sa0_param.ICNT5 = 5;
                  sa0_param.DIM5  = dimStride;
               }
            }
            else {
               uint32_t numPointsRadix4 = numPoints;
               uint32_t stride          = 1;
               while (numPointsRadix4 % 5 == 0) {
                  numPointsRadix4 = numPointsRadix4 / 5;
                  stride          = stride * 5;
               }
               sa0_param.ICNT0 = 5;
               dimStride       = stride;
               if (numRadix5Stages >= 1) {
                  sa0_param.ICNT1  = numPointsRadix4;
                  sa0_param.DIM1   = dimStride;
                  sa0_param.ICNT2  = numChannels;
                  sa0_param.DIM2   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix5Stages > 1) {
                  dimStride /= 5U;
                  sa0_param.ICNT2  = 5;
                  sa0_param.DIM2   = dimStride;
                  sa0_param.ICNT3  = numChannels;
                  sa0_param.DIM3   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix5Stages > 2) {
                  dimStride /= 5U;
                  sa0_param.ICNT3  = 5;
                  sa0_param.DIM3   = dimStride;
                  sa0_param.ICNT4  = numChannels;
                  sa0_param.DIM4   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix5Stages > 3) {
                  dimStride /= 5U;
                  sa0_param.ICNT4  = 5;
                  sa0_param.DIM4   = dimStride;
                  sa0_param.ICNT5  = numChannels;
                  sa0_param.DIM5   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix5Stages > 4) {
                  dimStride /= 5U;
                  sa0_param.ICNT5 = 5;
                  sa0_param.DIM5  = dimStride;
               }
            }

            uint32_t r5Total   = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix3Stages == 0U) ? numRadix5Stages : (numRadix5Stages + 1U);
            uint32_t r5DimCnt  = (r5Total > 5U) ? (r5Total - 5U) : 0U;
            uint32_t r5TailIcnt = 0U;
            uint32_t r5TailDim  = 0U;
            uint32_t i;
            if (r5DimCnt > 0U) {
               r5TailIcnt = numChannels;
               r5TailDim  = numPoints;
               r5DimCnt--;
            }

            /* SA2 for the digits outside SA0 */
            uint32_t r5Sa2TailCnt = (r5TailIcnt != 0U) ? 1U : 0U;
            uint32_t r5Sa2Dims    = r5DimCnt + r5Sa2TailCnt;
            uint32_t r5Sa2IterCnt = 1U;
            uint32_t sa2Stride    = dimStride / 5U;
            if (r5Sa2Dims > 0U) {
               sa2_param.ICNT1  = (r5DimCnt > 0U) ? 5U : r5TailIcnt;
               sa2_param.DIM1   = (r5DimCnt > 0U) ? sa2Stride : r5TailDim;
               sa2_param.DIMFMT = __SA_DIMFMT_2D;
               sa2Stride       /= 5U;
            }
            if (r5Sa2Dims > 1U) {
               sa2_param.ICNT2  = (r5DimCnt > 1U) ? 5U : r5TailIcnt;
               sa2_param.DIM2   = (r5DimCnt > 1U) ? sa2Stride : r5TailDim;
               sa2_param.DIMFMT = __SA_DIMFMT_3D;
               sa2Stride       /= 5U;
            }
            if (r5Sa2Dims > 2U) {
               sa2_param.ICNT3  = (r5DimCnt > 2U) ? 5U : r5TailIcnt;
               sa2_param.DIM3   = (r5DimCnt > 2U) ? sa2Stride : r5TailDim;
               sa2_param.DIMFMT = __SA_DIMFMT_4D;
               sa2Stride       /= 5U;
            }
            if (r5Sa2Dims > 3U) {
               sa2_param.ICNT4  = (r5DimCnt > 3U) ? 5U : r5TailIcnt;
               sa2_param.DIM4   = (r5DimCnt > 3U) ? sa2Stride : r5TailDim;
               sa2_param.DIMFMT = __SA_DIMFMT_5D;
               sa2Stride       /= 5U;
            }
            if (r5Sa2Dims > 4U) {
               sa2_param.ICNT5  = (r5DimCnt > 4U) ? 5U : r5TailIcnt;
               sa2_param.DIM5   = (r5DimCnt > 4U) ? sa2Stride : r5TailDim;
               sa2_param.DIMFMT = __SA_DIMFMT_6D;
            }
            for (i = 0U; i < r5DimCnt; i++) {
               r5Sa2IterCnt *= 5U;
            }
            if (r5Sa2TailCnt != 0U) {
               r5Sa2IterCnt *= r5TailIcnt;
            }
            pKerPrivArgs->r5Sa2IterCnt = r5Sa2IterCnt;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET)) = sa2_param;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET)) = sa0_param;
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
         se0_param.ICNT4 = numChannels;
         se0_param.DIM4  = numPoints;

         se0_param.ELETYPE                                                     = __SE_ELETYPE_32BIT_CMPLX_SWAP;
         se0_param.VECLEN                                                      = c7x::se_veclen<c7x::cfloat_vec>::value;
         se0_param.DIMFMT                                                      = __SE_DIMFMT_5D;
         se0_param.DECDIM1                                                     = __SE_DECDIM_DIM2;
         *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_RADIX3_PARAM_OFFSET)) = se0_param;

         se0_param.ICNT0 = elementSize;
         se0_param.ICNT1 = 2;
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
         sa0_param.ICNT4 = numChannels;
         sa0_param.DIM4  = numPoints;

         sa0_param.VECLEN                                                      = c7x::sa_veclen<c7x::cfloat_vec>::value;
         sa0_param.DIMFMT                                                      = __SA_DIMFMT_5D;
         sa0_param.DECDIM1                                                     = __SA_DECDIM_DIM2;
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
            se0_param.ICNT2 = numChannels;
            se0_param.DIM2  = numPoints;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_3D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET)) = se0_param;

            sa0_param.ICNT0 = 1;
            sa0_param.ICNT1 = 3;
            sa0_param.DIM1  = 1;
            sa0_param.ICNT2 = numChannels;
            sa0_param.DIM2  = numPoints;

            sa0_param.VECLEN = c7x::sa_veclen<c7x::cfloat_vec>::value;
            sa0_param.DIMFMT = __SA_DIMFMT_3D;
            *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET)) = sa0_param;
         }
         else {
            se0_param.ICNT0     = digitRevNumPoints / 3;
            se0_param.ICNT1     = 3;
            se0_param.DIM1      = digitRevNumPoints / 3;
            se0_param.ICNT2     = numDigitRevGrps * numChannels;
            se0_param.DIM2      = digitRevNumPoints;
            se0_param.TRANSPOSE = __SE_TRANSPOSE_64BIT;

            se0_param.ELETYPE = __SE_ELETYPE_32BIT_CMPLX_SWAP;
            se0_param.VECLEN  = c7x::se_veclen<c7x::cfloat_vec>::value;
            se0_param.DIMFMT  = __SE_DIMFMT_3D;
            *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET)) = se0_param;

            se0_param.TRANSPOSE = __SE_TRANSPOSE_OFF;
            sa0_param.ICNT0     = 3;

            uint32_t dim3Stride = numPoints;
            sa0_param.ICNT1     = numChannels;
            sa0_param.DIM1      = numPoints;
            sa0_param.DIMFMT    = __SA_DIMFMT_2D;
            if (numRadix4Stages == 0 && numRadix2Stages == 0 && numRadix5Stages == 0) {
               if (numRadix3Stages > 1) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT1  = 3;
                  sa0_param.DIM1   = dim3Stride;
                  sa0_param.ICNT2  = numChannels;
                  sa0_param.DIM2   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.ICNT3  = numChannels;
                  sa0_param.DIM3   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.ICNT4  = numChannels;
                  sa0_param.DIM4   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.ICNT5  = numChannels;
                  sa0_param.DIM5   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix3Stages > 5) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT5 = 3;
                  sa0_param.DIM5  = dim3Stride;
               }
            }
            else if ((numRadix4Stages > 0 || numRadix2Stages > 0) && numRadix5Stages == 0) {
               uint32_t numPointsRadix4 = numPoints;
               uint32_t stride          = 1;
               while (numPointsRadix4 % 3 == 0) {
                  numPointsRadix4 = numPointsRadix4 / 3;
                  stride          = stride * 3;
               }
               sa0_param.ICNT0 = 3;
               dim3Stride      = stride;
               if (numRadix3Stages >= 1) {
                  sa0_param.ICNT1  = numPointsRadix4;
                  sa0_param.DIM1   = dim3Stride;
                  sa0_param.ICNT2  = numChannels;
                  sa0_param.DIM2   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 1) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.ICNT3  = numChannels;
                  sa0_param.DIM3   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.ICNT4  = numChannels;
                  sa0_param.DIM4   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.ICNT5  = numChannels;
                  sa0_param.DIM5   = numPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT5 = 3;
                  sa0_param.DIM5  = dim3Stride;
               }
            }
            else {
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
                  sa0_param.ICNT2  = numDigitRevGrps * numChannels;
                  sa0_param.DIM2   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_3D;
               }
               if (numRadix3Stages > 1) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT2  = 3;
                  sa0_param.DIM2   = dim3Stride;
                  sa0_param.ICNT3  = numDigitRevGrps * numChannels;
                  sa0_param.DIM3   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_4D;
               }
               if (numRadix3Stages > 2) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT3  = 3;
                  sa0_param.DIM3   = dim3Stride;
                  sa0_param.ICNT4  = numDigitRevGrps * numChannels;
                  sa0_param.DIM4   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_5D;
               }
               if (numRadix3Stages > 3) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT4  = 3;
                  sa0_param.DIM4   = dim3Stride;
                  sa0_param.ICNT5  = numDigitRevGrps * numChannels;
                  sa0_param.DIM5   = digitRevNumPoints;
                  sa0_param.DIMFMT = __SA_DIMFMT_6D;
               }
               if (numRadix3Stages > 4) {
                  dim3Stride /= 3U;
                  sa0_param.ICNT5 = 3;
                  sa0_param.DIM5  = dim3Stride;
               }
            }

            uint32_t r3Total   = (numRadix4Stages == 0U && numRadix2Stages == 0U && numRadix5Stages == 0U) ? numRadix3Stages : (numRadix3Stages + 1U);
            uint32_t r3DimCnt  = (r3Total > 5U) ? (r3Total - 5U) : 0U;
            uint32_t i;

            uint32_t r3TailIcnt = 0U;
            uint32_t r3TailDim  = 0U;

            if (r3DimCnt > 0U) {
               if (numRadix5Stages > 0U) {
                  r3TailIcnt = numDigitRevGrps * numChannels;
                  r3TailDim  = digitRevNumPoints;
               }
               else {
                  r3TailIcnt = numChannels;
                  r3TailDim  = numPoints;
               }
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
         status = FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_init_ci(handle, bufParamsX, bufParamsW, bufParamsY,
                                                                             pKerInitArgs);
      }
   }
   return (status);
}

/* Scale and Conjugate input buffer in-place */
__INLINE_FUNC(ifft_i32fc_o32fc_scaleAndConjugate)
static inline c7x::cfloat_vec
ifft_i32fc_o32fc_scaleAndConjugate(c7x::cfloat_vec in, c7x::float_vec scaleVec, c7x::ulong_vec xorVec)
{
   return (c7x::as_cfloat_vec(scaleVec * c7x::as_float_vec(c7x::as_ulong_vec(in) ^ xorVec)));
}

void ifft_i32fc_o32fc_conjugate_exec_ci(void          *pX,
                                        c7x::ulong_vec xorVec,
                                        uint32_t       size,
                                        float          scale,
                                        void          *pBlock)
{

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   __SE_TEMPLATE_v1 se0_param = __gen_SE_TEMPLATE_v1();
   __SA_TEMPLATE_v1 sa0_param = __gen_SA_TEMPLATE_v1();
   cfloat *restrict pSrc      = (cfloat *) pX;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_CONJ_LOOP_PARAM_OFFSET));

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_CONJ_LOOP_PARAM_OFFSET));

   __SE0_OPEN(pX, se0_param);
   __SA0_OPEN(sa0_param);

   uint32_t i = 0;
   uint32_t loopCount = (size + c7x::element_count_of<c7x::cfloat_vec>::value - 1) / c7x::element_count_of<c7x::cfloat_vec>::value;
   c7x::cfloat_vec regIn, regStore;
   c7x::float_vec  scaleVec = __vload_dup(&scale);

   __vpred tmp;
   CV     *addr;

   for (i = 0; i < loopCount; i++) {
      regIn = c7x::strm_eng<0, c7x::cfloat_vec>::get_adv();
      /* FFTLIB_debugPrintFloatVector (c7x::as_float_vec (regIn)); */

      regStore = ifft_i32fc_o32fc_scaleAndConjugate(regIn, scaleVec, xorVec);
      /* FFTLIB_debugPrintFloatVector (c7x::as_float_vec (regStore)); */

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(&pSrc[0]);
      __vstore_pred(tmp, addr, regStore);
   }

   __SE0_CLOSE();
   __SA0_CLOSE();
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                           FFTLIB_F32         *pX,
                                                           FFTLIB_F32         *pW,
                                                           FFTLIB_F32         *pY)
{
   uint32_t      k, l;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;
   uint32_t      numPointsPerDft;
   uint32_t      numLeadingZeros;
   uint32_t      offsetBitReverse;
   uint32_t      seCnt1, seCnt2, seCnt3, seCnt6;

   __SE_TEMPLATE_v1 se0_param;
   __SE_TEMPLATE_v1 se1_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;
   cfloat *restrict pWLocal;
   cfloat *restrict pY0;
   cfloat *restrict pY1;
   cfloat *restrict pY2;
   cfloat *restrict pY3;
   cfloat *restrict pY4;
   cfloat *restrict pY5;
   cfloat *restrict pY6;
   cfloat *restrict pY7;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   typedef typename c7x::float_vec V;
   typedef V                      *VP;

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
   CV     vX01_lo, vX23_lo, vX01_hi, vX23_hi;
   cfloat twTemp;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;
   uint32_t bitRevChannels = pKerPrivArgs->numBitRevGrps;
   uint32_t bitRevPoints   = pKerPrivArgs->bitRevPoints;

   numPointsPerDft = bitRevPoints;
   pWLocal         = (cfloat *) pW;
   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec       = (c7x::ulong_vec)(0x0000000080000000);
   c7x::ulong_vec xorVecNoSwap = (c7x::ulong_vec)(0x8000000000000000);

#else
   c7x::ulong_vec xorVec       = (0x0000000080000000);
   c7x::ulong_vec xorVecNoSwap = (0x8000000000000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP1_PARAM_OFFSET));
   se1_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_TWID_PARAM_OFFSET));
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP1_PARAM_OFFSET));
   seCnt1    = numPointsPerDft >> 2;
   seCnt2    = numPointsPerDft >> 5;
   seCnt3    = numPoints / numPointsPerDft;

   while (numPointsPerDft >= 64) {

      seCnt6          = seCnt3 * numChannels;
      se0_param.ICNT1 = 2;
      se0_param.DIM1  = seCnt1 << 1; /* Quarters in order 0, N/2, N/4, 3N/4 */
      se0_param.ICNT2 = 2;
      se0_param.DIM2  = seCnt1;
      se0_param.ICNT3 = seCnt2;
      se0_param.DIM3  = 8; /* Number of 8-point fetches within each quarter */
      se0_param.ICNT4 = seCnt6;
      se0_param.DIM4  = numPointsPerDft; /* Number of DFT's for all channels    */
      __SE0_OPEN((void *) pSrc, se0_param);

      se1_param.ICNT1 = 3;
      se1_param.DIM1  = seCnt1; /* Twiddle factors for x1, x2 and x3      */
      se1_param.ICNT2 = seCnt2; /* Number of 8-point fetches within each  quarter*/
      se1_param.DIM2  = 8;
      se1_param.ICNT3 = seCnt6; /* Number of DFT's for all channels       */
      se1_param.DIM3  = 0;
      __SE1_OPEN((void *) pWLocal, se1_param);

      sa0_param.ICNT1 = 4;
      sa0_param.DIM1  = seCnt1; /* Save to each of the 4 quarters         */
      sa0_param.ICNT2 = seCnt2;
      sa0_param.DIM2  = 8;
      /* Number of 8-point stores within each quarter */
      sa0_param.ICNT3 = seCnt6;
      sa0_param.DIM3  = numPointsPerDft; /* Number of DFT's */
      __SA0_OPEN(sa0_param);

      /* Loop is unrolled twice for better optimization */
      for (k = 0; k < numPoints * numChannels; k += 64) {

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
   }

   if (numPointsPerDft == 16) {
      /* 16-point stage */
      se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP2_PARAM_OFFSET));
      __SE0_OPEN((void *) pSrc, se0_param);
      __SE1_OPEN((void *) (pSrc + 8), se0_param);

      sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP2_PARAM_OFFSET));
      __SA0_OPEN(sa0_param);

      vTwX1 = *((CVP) pWLocal);
      vTwX2 = *((CVP) (pWLocal + 4));
      vTwX3 = *((CVP) (pWLocal + 8));

#if __C7X_HOSTEM__
      vTwX1 = CV(vTwX1.lo(), vTwX1.lo());
      vTwX2 = CV(vTwX2.lo(), vTwX2.lo());
      vTwX3 = CV(vTwX3.lo(), vTwX3.lo());
#else
      vTwX1 = (CV) (vTwX1.lo(), vTwX1.lo());
      vTwX2 = (CV) (vTwX2.lo(), vTwX2.lo());
      vTwX3 = (CV) (vTwX3.lo(), vTwX3.lo());
#endif

      for (k = 0; k < numPoints * numChannels; k += 32) {
         vX_0    = c7x::strm_eng<0, CV>::get_adv();
         vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
         vX_N_2  = c7x::strm_eng<1, CV>::get_adv();
         vX_3N_4 = c7x::strm_eng<1, CV>::get_adv();

         vSum1  = vX_0 + vX_N_2;
         vSum2  = vX_N_4 + vX_3N_4;
         vDiff1 = vX_0 - vX_N_2;
         vDiff2 = vX_N_4 - vX_3N_4;

         vX0Temp = vSum1 + vSum2;
         vX1Temp = vDiff1 - __vcrot90sp_vv(vDiff2);
         vX2Temp = vSum1 - vSum2;
         vX3Temp = vDiff1 + __vcrot90sp_vv(vDiff2);

         vX0 = vX0Temp;
         vX1 = __complex_multiply(vX1Temp, vTwX1);
         vX2 = __complex_multiply(vX2Temp, vTwX2);
         vX3 = __complex_multiply(vX3Temp, vTwX3);

#if __C7X_HOSTEM__
         __vpred tmp = c7x::strm_agen<0, CV>::get_vpred();
         CVP     addr;
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, CV(vX0.lo(), vX2.lo()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, CV(vX1.lo(), vX3.lo()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, CV(vX0.hi(), vX2.hi()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, CV(vX1.hi(), vX3.hi()));
#else
         __vpred tmp = c7x::strm_agen<0, CV>::get_vpred();
         CVP     addr;
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, (CV) (vX0.lo(), vX2.lo()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, (CV) (vX1.lo(), vX3.lo()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, (CV) (vX0.hi(), vX2.hi()));

         tmp  = c7x::strm_agen<0, CV>::get_vpred();
         addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
         __vstore_pred(tmp, addr, (CV) (vX1.hi(), vX3.hi()));
#endif
      }
      __SA0_CLOSE();
      __SE0_CLOSE();
      __SE1_CLOSE();
   }
   else {
      /* 32-point stage */
      se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
      __SE0_OPEN((void *) pSrc, se0_param);

      sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
      __SA0_OPEN(sa0_param);

      vTwX1 = *((CVP) pWLocal);
      vTwX2 = *((CVP) (pWLocal + 8));
      vTwX3 = *((CVP) (pWLocal + 16));

      for (k = 0; k < numPoints * numChannels; k += 32) {
         vX_0    = c7x::strm_eng<0, CV>::get_adv();
         vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
         vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
         vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

         vSum1  = vX_0 + vX_N_2;
         vSum2  = vX_N_4 + vX_3N_4;
         vDiff1 = vX_0 - vX_N_2;
         vDiff2 = vX_N_4 - vX_3N_4;

         vX0Temp = vSum1 + vSum2;
         vX1Temp = vDiff1 - __vcrot90sp_vv(vDiff2);
         vX2Temp = vSum1 - vSum2;
         vX3Temp = vDiff1 + __vcrot90sp_vv(vDiff2);

         vX0 = vX0Temp;
         vX1 = __complex_multiply(vX1Temp, vTwX1);
         vX2 = __complex_multiply(vX2Temp, vTwX2);
         vX3 = __complex_multiply(vX3Temp, vTwX3);

         __vpred tmp = c7x::strm_agen<0, CV>::get_vpred();
         CVP     addr;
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
      __SE0_CLOSE();
      __SA0_CLOSE();
   }

   numPointsPerDft >>= 2;
   pWLocal += numPointsPerDft * 3;

   if (numPointsPerDft == 4) {
      /* 4-point stage with bit-reversal */

      if (numPoints == 16) {

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP4_PARAM_OFFSET));
         __SE0_OPEN((void *) pSrc, se0_param);

         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP4_PARAM_OFFSET));
         __SA0_OPEN(sa0_param);

         for (k = 0; k < numChannels << 4; k += 32) {
            vX_0    = c7x::strm_eng<0, CV>::get_adv();
            vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
            vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
            vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

            vSum1  = vX_0 + vX_N_2;
            vSum2  = vX_N_4 + vX_3N_4;
            vDiff1 = vX_0 - vX_N_2;
            vDiff2 = vX_N_4 - vX_3N_4;

            vX0 = vSum1 + vSum2;
            vX1 = vDiff1 - __vcrot90sp_vv(vDiff2);
            vX2 = vSum1 - vSum2;
            vX3 = vDiff1 + __vcrot90sp_vv(vDiff2);

            /* permute + store = vstore reverse bit */
            vX0 = ifft_i32fc_o32fc_scaleAndConjugate(vX0, scaleVec, xorVec);
            vX1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1, scaleVec, xorVec);
            vX2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2, scaleVec, xorVec);
            vX3 = ifft_i32fc_o32fc_scaleAndConjugate(vX3, scaleVec, xorVec);

            vX01_lo = c7x::as_cfloat_vec(__vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1), c7x::as_uchar_vec(vX0)));
            vX23_lo = c7x::as_cfloat_vec(__vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3), c7x::as_uchar_vec(vX2)));
            vX01_hi = c7x::as_cfloat_vec(__vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1), c7x::as_uchar_vec(vX0)));
            vX23_hi = c7x::as_cfloat_vec(__vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3), c7x::as_uchar_vec(vX2)));

            __vpred tmp = c7x::strm_agen<0, CV>::get_vpred();
            CVP     addr;
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_hi);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_hi);
         }
         __SE0_CLOSE();
         __SA0_CLOSE();
      }
      else {
         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP5_PARAM_OFFSET));
         __SE0_OPEN((void *) pSrc, se0_param);

         numLeadingZeros = __norm((int32_t) (bitRevPoints - 1)) + 1;

         /* pY0 = &pDst[0x00000000u]; */
         /* pY1 = &pDst[0x40000000u >> numLeadingZeros]; */
         /* pY2 = &pDst[0x80000000u >> numLeadingZeros]; */
         /* pY3 = &pDst[0xC0000000u >> numLeadingZeros]; */

         pY0 = (pDst);
         pY1 = (pDst + (0x40000000u >> numLeadingZeros));
         pY2 = (pDst + (0x80000000u >> numLeadingZeros));
         pY3 = (pDst + (0xC0000000u >> numLeadingZeros));

#ifdef CL7X_HE_CFLOAT_PTR_BUG
         float *myPY0 = (float *) pY0;
         float *myPY1 = (float *) pY1;
         float *myPY2 = (float *) pY2;
         float *myPY3 = (float *) pY3;
#endif

         for (l = 0; l < bitRevChannels; l++) {
            for (k = 0; k < bitRevPoints >> 3; k += 4) {
               offsetBitReverse = __bit_reverse(k) >> numLeadingZeros;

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

               /* __vstore_reverse_bit ((CVP) &pY0[offsetBitReverse],
                */
               /*                       vX0); */
               /* __vstore_reverse_bit ((CVP) &pY1[offsetBitReverse],
                */
               /*                       vX1); */
               /* __vstore_reverse_bit ((CVP) &pY2[offsetBitReverse],
                */
               /*                       vX2); */
               /* __vstore_reverse_bit ((CVP) &pY3[offsetBitReverse],
                */
               /*                       vX3); */

               /* permute + store = vstore reverse bit */
               vX0 = ifft_i32fc_o32fc_scaleAndConjugate(vX0, scaleVec, xorVecNoSwap);
               vX1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1, scaleVec, xorVecNoSwap);
               vX2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2, scaleVec, xorVecNoSwap);
               vX3 = ifft_i32fc_o32fc_scaleAndConjugate(vX3, scaleVec, xorVecNoSwap);

               __vstore_reverse_bit((VP) (pY0 + offsetBitReverse), c7x::reinterpret<V>(vX0));
               __vstore_reverse_bit((VP) (pY1 + offsetBitReverse), c7x::reinterpret<V>(vX1));
               __vstore_reverse_bit((VP) (pY2 + offsetBitReverse), c7x::reinterpret<V>(vX2));
               __vstore_reverse_bit((VP) (pY3 + offsetBitReverse), c7x::reinterpret<V>(vX3));
            }

#ifdef CL7X_HE_CFLOAT_PTR_BUG
            myPY0 += (bitRevPoints << 1);
            myPY1 += (bitRevPoints << 1);
            myPY2 += (bitRevPoints << 1);
            myPY3 += (bitRevPoints << 1);

            pY0 = (cfloat *) myPY0;
            pY1 = (cfloat *) myPY1;
            pY2 = (cfloat *) myPY2;
            pY3 = (cfloat *) myPY3;

#else
            pY0 += bitRevPoints;
            pY1 += bitRevPoints;
            pY2 += bitRevPoints;
            pY3 += bitRevPoints;
#endif
         }
         __SE0_CLOSE();
      }
   }
   else {
      /* 4-point stage followed by 2-point stage with bit-reversal */

#if __C7X_HOSTEM__
      pWLocal += 1;
      twTemp = *pWLocal;
      vTwX1  = CV(twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX2  = CV(twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX3  = CV(twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
#else
      pWLocal += 1;
      twTemp = *pWLocal;
      vTwX1  = (CV) (twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX2  = (CV) (twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
      pWLocal += 2;
      twTemp = *pWLocal;
      vTwX3  = (CV) (twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp, twTemp);
#endif

      if (numPoints == 32) {
         CV vX01_2PtDft_1_lo, vX23_2PtDft_1_lo, vX01_2PtDft_2_lo, vX23_2PtDft_2_lo;
         CV vX01_2PtDft_1_hi, vX23_2PtDft_1_hi, vX01_2PtDft_2_hi, vX23_2PtDft_2_hi;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP6_PARAM_OFFSET));
         __SE0_OPEN((void *) pSrc, se0_param);

         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP6_PARAM_OFFSET));
         __SA0_OPEN(sa0_param);

         for (k = 0; k < numChannels << 5; k += 64) {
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
            vX1 = vDiff1 - __vcrot90sp_vv(vDiff2);
            vX2 = vSum1 - vSum2;
            vX3 = vDiff1 + __vcrot90sp_vv(vDiff2);

            vSum1_1  = vX_0_1 + vX_N_2_1;
            vSum2_1  = vX_N_4_1 + vX_3N_4_1;
            vDiff1_1 = vX_0_1 - vX_N_2_1;
            vDiff2_1 = vX_N_4_1 - vX_3N_4_1;

            vX0Temp = vSum1_1 + vSum2_1;
            vX1Temp = vDiff1_1 - __vcrot90sp_vv(vDiff2_1);
            vX2Temp = vSum1_1 - vSum2_1;
            vX3Temp = vDiff1_1 + __vcrot90sp_vv(vDiff2_1);

            vX0_1 = vX0Temp;
            vX1_1 = __complex_multiply(vX1Temp, vTwX1);
            vX2_1 = __complex_multiply(vX2Temp, vTwX2);
            vX3_1 = __complex_multiply(vX3Temp, vTwX3);

            vX0_2PtDft_1 = vX0 + vX0_1;
            vX0_2PtDft_2 = vX0 - vX0_1;
            vX1_2PtDft_1 = vX1 + vX1_1;
            vX1_2PtDft_2 = vX1 - vX1_1;
            vX2_2PtDft_1 = vX2 + vX2_1;
            vX2_2PtDft_2 = vX2 - vX2_1;
            vX3_2PtDft_1 = vX3 + vX3_1;
            vX3_2PtDft_2 = vX3 - vX3_1;

            vX0_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX0_2PtDft_1, scaleVec, xorVec);
            vX0_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX0_2PtDft_2, scaleVec, xorVec);
            vX1_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1_2PtDft_1, scaleVec, xorVec);
            vX1_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX1_2PtDft_2, scaleVec, xorVec);
            vX2_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX2_2PtDft_1, scaleVec, xorVec);
            vX2_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2_2PtDft_2, scaleVec, xorVec);
            vX3_2PtDft_1 = ifft_i32fc_o32fc_scaleAndConjugate(vX3_2PtDft_1, scaleVec, xorVec);
            vX3_2PtDft_2 = ifft_i32fc_o32fc_scaleAndConjugate(vX3_2PtDft_2, scaleVec, xorVec);

            /* Permute to obtain bit-reversal order */
            vX01_2PtDft_1_lo = c7x::as_cfloat_vec(
                __vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1_2PtDft_1), c7x::as_uchar_vec(vX0_2PtDft_1)));
            vX23_2PtDft_1_lo = c7x::as_cfloat_vec(
                __vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3_2PtDft_1), c7x::as_uchar_vec(vX2_2PtDft_1)));
            vX01_2PtDft_2_lo = c7x::as_cfloat_vec(
                __vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1_2PtDft_2), c7x::as_uchar_vec(vX0_2PtDft_2)));
            vX23_2PtDft_2_lo = c7x::as_cfloat_vec(
                __vpermll_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3_2PtDft_2), c7x::as_uchar_vec(vX2_2PtDft_2)));
            vX01_2PtDft_1_hi = c7x::as_cfloat_vec(
                __vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1_2PtDft_1), c7x::as_uchar_vec(vX0_2PtDft_1)));
            vX23_2PtDft_1_hi = c7x::as_cfloat_vec(
                __vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3_2PtDft_1), c7x::as_uchar_vec(vX2_2PtDft_1)));
            vX01_2PtDft_2_hi = c7x::as_cfloat_vec(
                __vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX1_2PtDft_2), c7x::as_uchar_vec(vX0_2PtDft_2)));
            vX23_2PtDft_2_hi = c7x::as_cfloat_vec(
                __vpermhh_yvvv(FFTLIB_permCtrlBitRev4, c7x::as_uchar_vec(vX3_2PtDft_2), c7x::as_uchar_vec(vX2_2PtDft_2)));

            __vpred tmp = c7x::strm_agen<0, CV>::get_vpred();
            CVP     addr;
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_2PtDft_1_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_2PtDft_1_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_2PtDft_2_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_2PtDft_2_lo);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_2PtDft_1_hi);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_2PtDft_1_hi);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX01_2PtDft_2_hi);

            tmp  = c7x::strm_agen<0, CV>::get_vpred();
            addr = c7x::strm_agen<0, CV>::get_adv(pDst);
            __vstore_pred(tmp, addr, vX23_2PtDft_2_hi);
         }
         __SE0_CLOSE();
         __SA0_CLOSE();
      }
      else {
         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP7_PARAM_OFFSET));
         __SE0_OPEN((void *) pSrc, se0_param);

         numLeadingZeros = __norm((int32_t) (bitRevPoints - 1)) + 1;

         /* pY0 = &pDst[0x00000000u]; */
         /* pY1 = &pDst[0x80000000u >> numLeadingZeros]; */
         /* pY2 = &pDst[0x20000000u >> numLeadingZeros]; */
         /* pY3 = &pDst[0xA0000000u >> numLeadingZeros]; */
         /* pY4 = &pDst[0x40000000u >> numLeadingZeros]; */
         /* pY5 = &pDst[0xC0000000u >> numLeadingZeros]; */
         /* pY6 = &pDst[0x60000000u >> numLeadingZeros]; */
         /* pY7 = &pDst[0xE0000000u >> numLeadingZeros]; */

         pY0 = (pDst);
         pY1 = (pDst + (0x80000000u >> numLeadingZeros));
         pY2 = (pDst + (0x20000000u >> numLeadingZeros));
         pY3 = (pDst + (0xA0000000u >> numLeadingZeros));
         pY4 = (pDst + (0x40000000u >> numLeadingZeros));
         pY5 = (pDst + (0xC0000000u >> numLeadingZeros));
         pY6 = (pDst + (0x60000000u >> numLeadingZeros));
         pY7 = (pDst + (0xE0000000u >> numLeadingZeros));

#ifdef CL7X_HE_CFLOAT_PTR_BUG
         float *myPY0 = (float *) pY0;
         float *myPY1 = (float *) pY1;
         float *myPY2 = (float *) pY2;
         float *myPY3 = (float *) pY3;
         float *myPY4 = (float *) pY4;
         float *myPY5 = (float *) pY5;
         float *myPY6 = (float *) pY6;
         float *myPY7 = (float *) pY7;
#endif

         for (l = 0; l < bitRevChannels; l++) {
            for (k = 0; k < bitRevPoints >> 3; k += 8) {
               offsetBitReverse = __bit_reverse(k) >> numLeadingZeros;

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

               __vstore_reverse_bit((VP) (pY0 + offsetBitReverse), c7x::reinterpret<V>(vX0_2PtDft_1));
               __vstore_reverse_bit((VP) (pY1 + offsetBitReverse), c7x::reinterpret<V>(vX0_2PtDft_2));
               __vstore_reverse_bit((VP) (pY2 + offsetBitReverse), c7x::reinterpret<V>(vX1_2PtDft_1));
               __vstore_reverse_bit((VP) (pY3 + offsetBitReverse), c7x::reinterpret<V>(vX1_2PtDft_2));
               __vstore_reverse_bit((VP) (pY4 + offsetBitReverse), c7x::reinterpret<V>(vX2_2PtDft_1));
               __vstore_reverse_bit((VP) (pY5 + offsetBitReverse), c7x::reinterpret<V>(vX2_2PtDft_2));
               __vstore_reverse_bit((VP) (pY6 + offsetBitReverse), c7x::reinterpret<V>(vX3_2PtDft_1));
               __vstore_reverse_bit((VP) (pY7 + offsetBitReverse), c7x::reinterpret<V>(vX3_2PtDft_2));
            }

#ifdef CL7X_HE_CFLOAT_PTR_BUG
            myPY0 += (bitRevPoints << 1);
            myPY1 += (bitRevPoints << 1);
            myPY2 += (bitRevPoints << 1);
            myPY3 += (bitRevPoints << 1);
            myPY4 += (bitRevPoints << 1);
            myPY5 += (bitRevPoints << 1);
            myPY6 += (bitRevPoints << 1);
            myPY7 += (bitRevPoints << 1);

            pY0 = (cfloat *) myPY0;
            pY1 = (cfloat *) myPY1;
            pY2 = (cfloat *) myPY2;
            pY3 = (cfloat *) myPY3;
            pY4 = (cfloat *) myPY4;
            pY5 = (cfloat *) myPY5;
            pY6 = (cfloat *) myPY6;
            pY7 = (cfloat *) myPY7;

#else
            pY0 += bitRevPoints;
            pY1 += bitRevPoints;
            pY2 += bitRevPoints;
            pY3 += bitRevPoints;
            pY4 += bitRevPoints;
            pY5 += bitRevPoints;
            pY6 += bitRevPoints;
            pY7 += bitRevPoints;
#endif
         }
         __SE0_CLOSE();
      }
   }

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec32_ci(FFTLIB_kernelHandle handle,
                                                 FFTLIB_F32         *pX,
                                                 FFTLIB_F32         *pW,
                                                 FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;
   cfloat *restrict pWLocal;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   typedef typename c7x::float_vec V;
   typedef V                      *VP;

   CV     vX_0, vX_N_4, vX_N_2, vX_3N_4;
   CV     vSum1, vSum2, vDiff1, vDiff2;
   CV     vTwX1, vTwX2, vTwX3;
   CV     vX0, vX1, vX2, vX3;
   CV     vX_0_1, vX_N_4_1, vX_N_2_1, vX_3N_4_1;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;

   pWLocal         = (cfloat *) pW;
   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVecNoSwap = (c7x::ulong_vec)(0x8000000000000000);

#else
   c7x::ulong_vec xorVecNoSwap = (0x8000000000000000U);
#endif

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   vTwX1 = *((CVP) pWLocal);
   vTwX2 = *((CVP) (pWLocal + 8));
   vTwX3 = *((CVP) (pWLocal + 16));

   /* 17 + trip_cnt * 5 */
   for (k = 0; k < numPoints * numChannels; k += 32) {
      vX_0    = c7x::strm_eng<0, CV>::get_adv();
      vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
      vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
      vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

      vSum1  = vX_0 + vX_N_2;
      vSum2  = vX_N_4 + vX_3N_4;
      vDiff1 = vX_0 - vX_N_2;
      vDiff2 = vX_N_4 - vX_3N_4;

      vX0 = vSum1 + vSum2;
      vX1 = __complex_multiply(vDiff1 - __vcrot90sp_vv(vDiff2), vTwX1);
      vX2 = __complex_multiply(vSum1 - vSum2, vTwX2);
      vX3 = __complex_multiply(vDiff1 + __vcrot90sp_vv(vDiff2), vTwX3);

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

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_32PT_16PT_LOOP2_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);
   __SE1_OPEN((void *) (pSrc + 4), se0_param);
   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   __cfloat2 twX1 = *((__cfloat2 *) (pWLocal + 24));
   __cfloat2 twX2 = *((__cfloat2 *) (pWLocal + 26));
   __cfloat2 twX3 = *((__cfloat2 *) (pWLocal + 28));
#if __C7X_HOSTEM__
   vTwX1 = CV(twX1, twX1, twX1, twX1);
   vTwX2 = CV(twX2, twX2, twX2, twX2);
   vTwX3 = CV(twX3, twX3, twX3, twX3);
#else
   vTwX1 = (CV) (twX1, twX1, twX1, twX1);
   vTwX2 = (CV) (twX2, twX2, twX2, twX2);
   vTwX3 = (CV) (twX3, twX3, twX3, twX3);
#endif

   /* 33 + trip_cnt * 9 */
   for (k = 0; k < numPoints * numChannels; k += 32) {
      vX_0    = c7x::strm_eng<0, CV>::get_adv();
      vX_N_4  = c7x::strm_eng<0, CV>::get_adv();
      vX_N_2  = c7x::strm_eng<0, CV>::get_adv();
      vX_3N_4 = c7x::strm_eng<0, CV>::get_adv();

      vX_0_1    = c7x::strm_eng<1, CV>::get_adv();
      vX_N_4_1  = c7x::strm_eng<1, CV>::get_adv();
      vX_N_2_1  = c7x::strm_eng<1, CV>::get_adv();
      vX_3N_4_1 = c7x::strm_eng<1, CV>::get_adv();

      vX0 = vX_0 + c7x::as_cfloat_vec(c7x::as_float_vec(vX_0_1) * FFTLIB_signPairs);
      vX1 = __complex_conjugate_multiply(vTwX1, vX_N_4 + c7x::as_cfloat_vec(c7x::as_float_vec(vX_N_4_1) * FFTLIB_signPairs));
      vX2 = __complex_conjugate_multiply(vTwX2, vX_N_2 + c7x::as_cfloat_vec(c7x::as_float_vec(vX_N_2_1) * FFTLIB_signPairs));
      vX3 = __complex_conjugate_multiply(vTwX3, vX_3N_4 + c7x::as_cfloat_vec(c7x::as_float_vec(vX_3N_4_1) * FFTLIB_signPairs));

      vSum1  = vX0 + vX2;
      vSum2  = vX1 + vX3;
      vDiff1 = vX0 - vX2;
      vDiff2 = vX1 - vX3;

      vX0 = vSum1 + vSum2;
      vX1 = vDiff1 - __vcrot270sp_vv(vDiff2);
      vX2 = vSum1 - vSum2;
      vX3 = vDiff1 + __vcrot270sp_vv(vDiff2);
      vX0 = ifft_i32fc_o32fc_scaleAndConjugate(vX0, scaleVec, xorVecNoSwap);
      vX1 = ifft_i32fc_o32fc_scaleAndConjugate(vX1, scaleVec, xorVecNoSwap);
      vX2 = ifft_i32fc_o32fc_scaleAndConjugate(vX2, scaleVec, xorVecNoSwap);
      vX3 = ifft_i32fc_o32fc_scaleAndConjugate(vX3, scaleVec, xorVecNoSwap);

      CVP addr;

      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_reverse_bit((VP) addr, c7x::reinterpret<V>(vX0));

      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_reverse_bit((VP) addr, c7x::reinterpret<V>(vX1));

      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_reverse_bit((VP) addr, c7x::reinterpret<V>(vX2));

      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_reverse_bit((VP) addr, c7x::reinterpret<V>(vX3));
   }
   __SA0_CLOSE();
   __SE0_CLOSE();
   __SE1_CLOSE();

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec16_ci(FFTLIB_kernelHandle handle,
                                                 FFTLIB_F32         *pX,
                                                 FFTLIB_F32         *pW,
                                                 FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;
   cfloat *restrict pWLocal;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;

   pWLocal         = (cfloat *) pW;
   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

   uint32_t iter = numPoints * numChannels;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP2_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   cfloat tw0 = pWLocal[0];
#if __C7X_HOSTEM__
   CV vTw01 = CV(tw0, tw0, tw0, tw0, tw0, pWLocal[1], pWLocal[2], pWLocal[3]);
#else
   CV vTw01 = (CV) (tw0, tw0, tw0, tw0, tw0, pWLocal[1], pWLocal[2], pWLocal[3]);
#endif
   CV vTw23 = *((CVP) (pWLocal + 4));
   CV      vec0, vec1, vec2, sum, diff, crotdiff, temp0, temp1;
   __vpred tmp;
   CVP     addr;

   /* 18 + trip_cnt * 7 */
   for (k = 0; k < iter; k += 32) {
      /* unroll 0 */
      vec1 = c7x::strm_eng<0, CV>::get_adv();
      vec2 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec1 + vec2;
      diff     = vec1 - vec2;
      crotdiff = __vcrot270sp_vv(diff);
#if __C7X_HOSTEM__
      temp0 = CV(sum.lo(), diff.lo());
      temp1 = CV(sum.hi(), crotdiff.hi());
#else
      temp0 = (CV) (sum.lo(), diff.lo());
      temp1 = (CV) (sum.hi(), crotdiff.hi());
#endif

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, __complex_multiply(temp0 + temp1, vTw01));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, __complex_multiply(temp0 - temp1, vTw23));

      /* unroll 1 */
      vec1 = c7x::strm_eng<0, CV>::get_adv();
      vec2 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec1 + vec2;
      diff     = vec1 - vec2;
      crotdiff = __vcrot270sp_vv(diff);
#if __C7X_HOSTEM__
      temp0 = CV(sum.lo(), diff.lo());
      temp1 = CV(sum.hi(), crotdiff.hi());
#else
      temp0 = (CV) (sum.lo(), diff.lo());
      temp1 = (CV) (sum.hi(), crotdiff.hi());
#endif

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, __complex_multiply(temp0 + temp1, vTw01));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pSrc);
      __vstore_pred(tmp, addr, __complex_multiply(temp0 - temp1, vTw23));
   }

   __SA0_CLOSE();
   __SE0_CLOSE();

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_32PT_16PT_LOOP2_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP2_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   /* 21 + trip_cnt * 12 */
   for (k = 0; k < iter; k += 64) {
      /* unroll 0 */
      vec0 = c7x::strm_eng<0, CV>::get_adv();
      vec1 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec0 + vec1;
      diff     = vec0 - vec1;
      crotdiff = __vcrot270sp_vv(diff);
      temp0    = __pack_consec_low(diff, sum);
      temp1    = __pack_consec_high(crotdiff, sum);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 + temp1, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 - temp1, scaleVec, xorVec));

      /* unroll 1 */
      vec0 = c7x::strm_eng<0, CV>::get_adv();
      vec1 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec0 + vec1;
      diff     = vec0 - vec1;
      crotdiff = __vcrot270sp_vv(diff);
      temp0    = __pack_consec_low(diff, sum);
      temp1    = __pack_consec_high(crotdiff, sum);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 + temp1, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 - temp1, scaleVec, xorVec));

      /* unroll 2 */
      vec0 = c7x::strm_eng<0, CV>::get_adv();
      vec1 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec0 + vec1;
      diff     = vec0 - vec1;
      crotdiff = __vcrot270sp_vv(diff);
      temp0    = __pack_consec_low(diff, sum);
      temp1    = __pack_consec_high(crotdiff, sum);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 + temp1, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 - temp1, scaleVec, xorVec));

      /* unroll 3 */
      vec0 = c7x::strm_eng<0, CV>::get_adv();
      vec1 = c7x::strm_eng<0, CV>::get_adv();

      sum      = vec0 + vec1;
      diff     = vec0 - vec1;
      crotdiff = __vcrot270sp_vv(diff);
      temp0    = __pack_consec_low(diff, sum);
      temp1    = __pack_consec_high(crotdiff, sum);

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 + temp1, scaleVec, xorVec));

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      __vstore_pred(tmp, addr, ifft_i32fc_o32fc_scaleAndConjugate(temp0 - temp1, scaleVec, xorVec));
   }
   __SE0_CLOSE();
   __SA0_CLOSE();

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec8_ci(FFTLIB_kernelHandle handle,
                                                FFTLIB_F32         *pX,
                                                FFTLIB_F32         *pW,
                                                FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;
   cfloat *restrict pWLocal;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;

   pWLocal         = (cfloat *) pW;
   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

   cfloat         tw0      = pWLocal[0];
#if __C7X_HOSTEM__
   CV             tw       = CV(tw0, tw0, tw0, tw0, tw0, pWLocal[1], pWLocal[3], pWLocal[5]);
   CV             cw       = CV(tw0, tw0, tw0, pWLocal[3], tw0, tw0, tw0, pWLocal[3]);
#else
   CV             tw       = (CV) (tw0, tw0, tw0, tw0, tw0, pWLocal[1], pWLocal[3], pWLocal[5]);
   CV             cw       = (CV) (tw0, tw0, tw0, pWLocal[3], tw0, tw0, tw0, pWLocal[3]);
#endif
   CV      vec0, rVec0, sVec0, sum0, sSum0, rSum0, out;
   __vpred tmp;
   CVP     addr;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   /* 50 + trip_cnt * 8 */
   for (k = 0; k < numPoints * numChannels; k += 16) {
      vec0 = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves, c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(vec0) * FFTLIB_signHalves);
      sum0  = __complex_multiply(rVec0 + sVec0, tw);

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapPairs, c7x::reinterpret<c7x::uchar_vec>(sum0)));
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(sum0) * FFTLIB_signQuads);
      sSum0 = __complex_multiply(rVec0 + sVec0, cw);
      rSum0 = __swap(sSum0);
      out   = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(sSum0) * FFTLIB_signPairs) + rSum0;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      out  = ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec);
      __vstore_pred_reverse_bit(tmp, addr, out);

      vec0 = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapHalves, c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(vec0) * FFTLIB_signHalves);
      sum0  = __complex_multiply(rVec0 + sVec0, tw);

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapPairs, c7x::reinterpret<c7x::uchar_vec>(sum0)));
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(sum0) * FFTLIB_signQuads);
      sSum0 = __complex_multiply(rVec0 + sVec0, cw);
      rSum0 = __swap(sSum0);
      out   = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(sSum0) * FFTLIB_signPairs) + rSum0;

      tmp  = c7x::strm_agen<0, CV>::get_vpred();
      addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      out  = ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec);
      __vstore_pred_reverse_bit(tmp, addr, out);
   }
   __SA0_CLOSE();
   __SE0_CLOSE();

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec4_ci(FFTLIB_kernelHandle handle,
                                                FFTLIB_F32         *pX,
                                                FFTLIB_F32         *pW,
                                                FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;

   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

#if __C7X_HOSTEM__
   CV             cw       = c7x::as_cfloat_vec(c7x::float_vec(0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f));
#else
   CV             cw       = c7x::as_cfloat_vec((c7x::float_vec) (0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f));
#endif
   CV             vec0, rVec0, sVec0, sum0, sSum0, rSum0, out;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   /* 30 + trip_cnt * 3 */
   for (k = 0; k < numPoints * numChannels; k += 8) {
      vec0 = c7x::strm_eng<0, CV>::get_adv();

      rVec0 = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlSwapPairs, c7x::reinterpret<c7x::uchar_vec>(vec0)));
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(vec0) * FFTLIB_signQuads);
      sum0  = rVec0 + sVec0;

      sSum0 = __complex_multiply(sum0, cw);
      rSum0 = __swap(sSum0);
      out   = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(sSum0) * FFTLIB_signPairs) + rSum0;

      out = c7x::reinterpret<CV>(__permute_cntrl(FFTLIB_permCtrlBitRev4, c7x::reinterpret<c7x::uchar_vec>(out)));

      __vpred tmp  = c7x::strm_agen<0, CV>::get_vpred();
      CVP     addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      out          = ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec);
      __vstore_pred(tmp, addr, out);
   }
   __SA0_CLOSE();
   __SE0_CLOSE();

   return (status);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec2_ci(FFTLIB_kernelHandle handle,
                                                FFTLIB_F32         *pX,
                                                FFTLIB_F32         *pW,
                                                FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;

   __SE_TEMPLATE_v1 se0_param;
   __SA_TEMPLATE_v1 sa0_param;

   cfloat *pSrc;
   cfloat *pDst;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock         = pKerPrivArgs->bufPblock;
   uint32_t numPoints      = pKerPrivArgs->numPoints;
   uint32_t numChannels    = pKerPrivArgs->numChannels;

   pSrc            = (cfloat *) pX;
   pDst            = (cfloat *) pY;

   float          scale    = 1.0;
   c7x::float_vec scaleVec = __vload_dup(&scale);

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

   CV             vec0, rVec0, sVec0, out;

   se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE_LOOP3_PARAM_OFFSET));
   __SE0_OPEN((void *) pSrc, se0_param);

   sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA_LOOP3_PARAM_OFFSET));
   __SA0_OPEN(sa0_param);

   /* 12 + trip_cnt * 1 */
   for (k = 0; k < numPoints * numChannels; k += 8) {
      vec0  = c7x::strm_eng<0, CV>::get_adv();
      rVec0 = __swap(vec0);
      sVec0 = c7x::reinterpret<CV>(c7x::reinterpret<c7x::float_vec>(vec0) * FFTLIB_signPairs);
      out   = rVec0 + sVec0;

      __vpred tmp  = c7x::strm_agen<0, CV>::get_vpred();
      CVP     addr = c7x::strm_agen<0, CV>::get_adv(pDst);
      out          = ifft_i32fc_o32fc_scaleAndConjugate(out, scaleVec, xorVec);
      __vstore_pred(tmp, addr, out);
   }
   __SA0_CLOSE();
   __SE0_CLOSE();

   return (status);
}

static inline void ifft_i32fc_o32fc_conjugateInput_ci(FFTLIB_kernelHandle handle, FFTLIB_F32 *pX)
{
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
   c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
   c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

   /* Scale by 1/N and conjugate for batched IFFT, then follow batched FFT implementation */
   ifft_i32fc_o32fc_conjugate_exec_ci((void *) pX, xorVec, (numPoints * numChannels), pKerPrivArgs->scale, pBlock);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjRadixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                               FFTLIB_F32         *pX,
                                                               FFTLIB_F32         *pW,
                                                               FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec32_ci(FFTLIB_kernelHandle handle,
                                                     FFTLIB_F32         *pX,
                                                     FFTLIB_F32         *pW,
                                                     FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec32_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec16_ci(FFTLIB_kernelHandle handle,
                                                     FFTLIB_F32         *pX,
                                                     FFTLIB_F32         *pW,
                                                     FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec16_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec8_ci(FFTLIB_kernelHandle handle,
                                                    FFTLIB_F32         *pX,
                                                    FFTLIB_F32         *pW,
                                                    FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec8_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec4_ci(FFTLIB_kernelHandle handle,
                                                    FFTLIB_F32         *pX,
                                                    FFTLIB_F32         *pW,
                                                    FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec4_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec2_ci(FFTLIB_kernelHandle handle,
                                                    FFTLIB_F32         *pX,
                                                    FFTLIB_F32         *pW,
                                                    FFTLIB_F32         *pY)
{
   ifft_i32fc_o32fc_conjugateInput_ci(handle, pX);

   return FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec2_ci(handle, pX, pW, pY);
}

FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32         *pX,
                                                              FFTLIB_F32         *pW,
                                                              FFTLIB_F32         *pY)
{
   uint32_t      k;
   FFTLIB_STATUS status = FFTLIB_SUCCESS;
   uint32_t      numPointsPerDft;
   uint32_t      seCnt1, seCnt2, seCnt3;

   __SE_TEMPLATE_v1 se0_param;
   __SE_TEMPLATE_v1 se1_param;
   __SA_TEMPLATE_v1 sa0_param;
   __SA_TEMPLATE_v1 sa1_param;
   __SA_TEMPLATE_v1 sa2_param;

   cfloat *pSrc;
   cfloat *pDst;
   cfloat *restrict pWLocal;

   typedef typename c7x::cfloat_vec CV;
   typedef CV                      *CVP;

   typedef typename c7x::float_vec V;
   /* typedef V* VP; */


   uint32_t numRadix5Stages = 0;
   uint32_t numRadix3Stages = 0;
   uint32_t numRadix4Stages = 0;
   uint32_t numRadix2Stages = 0;

   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *pKerPrivArgs =
       (FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs *) handle;
   uint8_t *pBlock      = pKerPrivArgs->bufPblock;
   uint32_t numPoints   = pKerPrivArgs->numPoints;
   uint32_t numChannels = pKerPrivArgs->numChannels;

   {
      numPointsPerDft = numPoints;

      float          scale    = 1.0;
      c7x::float_vec scaleVec = __vload_dup(&scale);

      /* Set xor vector to flip sign bit of imaginary component of cfloat pair */
#if defined(_HOST_BUILD)
      c7x::ulong_vec xorVec = (c7x::ulong_vec)(0x0000000080000000);

#else
      c7x::ulong_vec xorVec = (0x0000000080000000);
#endif

      /* Scale by 1/N and conjugate for batched IFFT, then follow batched FFT implementation */
      ifft_i32fc_o32fc_conjugate_exec_ci((void *) pX, xorVec, (numPointsPerDft * numChannels), pKerPrivArgs->scale,
                                         pBlock);

      seCnt3  = 1;
      pWLocal = (cfloat *) pW;

      numRadix5Stages     = pKerPrivArgs->numRadix5Stages;
      numRadix3Stages     = pKerPrivArgs->numRadix3Stages;
      numRadix4Stages     = pKerPrivArgs->numRadix4Stages;
      numRadix2Stages     = pKerPrivArgs->numRadix2Stages;
      uint32_t pureRadix5 = pKerPrivArgs->pureRadix5;
      uint32_t pureRadix3 = pKerPrivArgs->pureRadix3;

      uint32_t r5Sa2IterCnt = 0U;
      uint32_t r3Sa1IterCnt = 0U;
      /* Execute Radix-5 stages */
      if (numRadix5Stages > 0) {
         r5Sa2IterCnt = pKerPrivArgs->r5Sa2IterCnt;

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
         seCnt2 = (seCnt1 + 7) / 8;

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
            se1_param.ICNT3         = seCnt3 * numChannels;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = seCnt2 * seCnt3 * numChannels;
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
            seCnt2 = (seCnt1 + 7) / 8;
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
            se1_param.ICNT3         = seCnt3 * numChannels;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = seCnt2 * seCnt3 * numChannels;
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
            seCnt2 = (seCnt1 + 7) / 8;
            seCnt3 *= 5;

            __SE0_CLOSE();
            __SE1_CLOSE();
            __SA0_CLOSE();
         }
         else {
            /* Last stage of the Radix-5 + digit Reversal*/
            se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET));
            sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET));
            sa2_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET));

            __SE0_OPEN(pSrc, se0_param);
            uint32_t loopCnt = (((numPoints + 24) / 25) * numChannels) / r5Sa2IterCnt;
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
         }
      }

      if (numRadix3Stages > 0) {
         r3Sa1IterCnt = pKerPrivArgs->r3Sa1IterCnt;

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
         seCnt2 = (seCnt1 + 7) / 8;
         seCnt3 = numPoints / numPointsPerDft;

         /* Execute numRadix3Stages - 1 */
         for (uint32_t r3 = 0; r3 < (numRadix3Stages - 1); r3++) {
            se0_param.DIM1          = seCnt1;
            se0_param.ICNT2         = seCnt2;
            se0_param.ICNT3         = seCnt3;
            se0_param.DIM3          = numPointsPerDft;
            se0_param.DECDIM1_WIDTH = seCnt1;

            __SE0_OPEN(pSrc, se0_param);

            se1_param.DIM1          = seCnt1;
            se1_param.ICNT2         = seCnt2;
            se1_param.ICNT3         = seCnt3 * numChannels;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = ((seCnt2 * seCnt3 * numChannels) + 2) / 3;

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
            seCnt2 = (seCnt1 + 7) / 8;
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
            se1_param.ICNT3         = seCnt3 * numChannels;
            se1_param.DECDIM1_WIDTH = seCnt1;
            __SE1_OPEN(pWLocal, se1_param);

            sa0_param.DIM1          = seCnt1;
            sa0_param.ICNT2         = seCnt2;
            sa0_param.ICNT3         = seCnt3;
            sa0_param.DIM3          = numPointsPerDft;
            sa0_param.DECDIM1_WIDTH = seCnt1;
            __SA0_OPEN(sa0_param);

            uint32_t loopCnt = ((seCnt2 * seCnt3 * numChannels) + 2) / 3;

            if (numRadix4Stages == 0 && numRadix2Stages == 0) {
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
            else {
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
            }

            numPointsPerDft /= 3U;
            pWLocal += numPointsPerDft * 2;
            seCnt1 /= 3;
            seCnt2 = (seCnt1 + 7) / 8;
            seCnt3 *= 3;

            __SE0_CLOSE();
            __SE1_CLOSE();
            __SA0_CLOSE();
         }
         else {
            /* Last stage of the Radix-3 + digit Reversal*/
            se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET));
            sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET));
            sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET));

            __SE0_OPEN(pSrc, se0_param);
            uint32_t loopCnt = (((numPoints + 8) / 9) * numChannels) / r3Sa1IterCnt;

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
         pSrc = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pY : (cfloat *) pX;
         pDst = ((numRadix5Stages > 0) != (numRadix3Stages > 0)) ? (cfloat *) pX : (cfloat *) pY;

         if (numPointsPerDft >= 64) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if (numPointsPerDft == 32) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec32_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if (numPointsPerDft == 16) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec16_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if (numPointsPerDft == 8) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec8_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if (numPointsPerDft == 4) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec4_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
         else if (numPointsPerDft == 2) {
            FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec2_ci(handle, (FFTLIB_F32 *) pSrc, (FFTLIB_F32 *) pWLocal, (FFTLIB_F32 *) pDst);
         }
      }

      /* Digit Reversal for Radix-3 */
      if (numRadix3Stages > 0 && pureRadix3 == 0) {
         r3Sa1IterCnt = pKerPrivArgs->r3Sa1IterCnt;


         pSrc = (numRadix5Stages > 0) ? (cfloat *) pY : (cfloat *) pX;
         pDst = (numRadix5Stages > 0) ? (cfloat *) pX : (cfloat *) pY;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX3_REORDER_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX3_REORDER_PARAM_OFFSET));
         sa1_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA1_RADIX3_REORDER_PARAM_OFFSET));

         __SE0_OPEN(pSrc, se0_param);
         uint32_t loopCnt = ((numPoints / 3) * numChannels) / r3Sa1IterCnt;

         __SA1_OPEN(sa1_param);

         for (uint32_t iterSa1 = 0; iterSa1 < r3Sa1IterCnt; iterSa1++) {
            cfloat *pDstLocal = c7x::strm_agen<1, cfloat>::get_adv(pDst);
            __SA0_OPEN(sa0_param);

            CV vecIn;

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
         r5Sa2IterCnt = pKerPrivArgs->r5Sa2IterCnt;

         se0_param = *((__SE_TEMPLATE_v1 *) ((uint8_t *) pBlock + SE0_RADIX5_REORDER_PARAM_OFFSET));
         sa0_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA0_RADIX5_REORDER_PARAM_OFFSET));
         sa2_param = *((__SA_TEMPLATE_v1 *) ((uint8_t *) pBlock + SA2_RADIX5_REORDER_PARAM_OFFSET));

         pSrc = (cfloat *) pX;
         pDst = (cfloat *) pY;

         CV vecIn;

         uint32_t loopCnt = ((numPoints / 5) * numChannels) / r5Sa2IterCnt;

         __SE0_OPEN(pSrc, se0_param);
         __SA2_OPEN(sa2_param);

         for (uint32_t iterSa2 = 0; iterSa2 < r5Sa2IterCnt; iterSa2++) {
            cfloat *pDstLocal = c7x::strm_agen<2, cfloat>::get_adv(pDst);
            __SA0_OPEN(sa0_param);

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
         __SA2_CLOSE();
         __SE0_CLOSE();
      }
   }

   return (status);
}
