// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_PRIV_H_
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_PRIV_H_ 1

#include "FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc.h"

/*!
 * @brief Macro to define the size of bufPblock array of
 *        @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs structure.
 *
 */
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_PBLOCK_SIZE (29 * SE_PARAM_SIZE)

/*!
 * @brief Smallest number of points per channel handled by
 *        @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci
 */
#if defined(__C7504__) || defined(__C7524__)
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_RADIX_POW_OF_2_MIN_POINTS (32U)
#else
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_RADIX_POW_OF_2_MIN_POINTS (16U)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief This is a function pointer type that conforms to the
 *         declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci
 *         and @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_cn.
 */
typedef FFTLIB_STATUS (*pFxnFFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec)(FFTLIB_kernelHandle handle,
                                                                         FFTLIB_F32 *restrict pX,
                                                                         FFTLIB_F32 *restrict pW,
                                                                         FFTLIB_F32 *restrict pY);

/*!
 *  @brief This function is the initialization function for the C7x
 *         implementation of the kernel. The function declaration conforms
 *         to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init.
 *
 *  @details This function determines the configuration for the streaming
 *           engine based on the function call parameters, and the
 *           configuration is saved in bufPblock array. When
 *           @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci runs, it merely
 *           retrieves the configuration from the bufPblock and uses it to set
 *           up the hardware resources.
 *
 *  @param [in]  handle       :  Active handle to the kernel
 *  @param [in]  bufParamsX   :  Pointer to the structure containing dimensional
 *                               information of input buffer
 *  @param [in]  bufParamsW   :  Pointer to the structure containing dimensional
 *                               information of twiddle factor buffer
 *  @param [in]  bufParamsY   :  Pointer to the structure containing dimensional
 *                               information of output buffer
 *  @param [in]  pKerInitArgs :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_init_ci(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs);

/*!
 *  @brief This function is the main compute function, and performs
 *         the batched inverse FFT computation using the C7x implementation. The function
 *         declaration conforms to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32         *pX,
                                                              FFTLIB_F32         *pW,
                                                              FFTLIB_F32         *pY);

/*!
 *  @brief This function is the initialization function for the C7x
 *         radix-4/radix-2 implementation of the kernel, used when the
 *         number of points per channel is a power of 2. The function declaration
 *         conforms to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init.
 *
 *  @param [in]  handle       :  Active handle to the kernel
 *  @param [in]  bufParamsX   :  Pointer to the structure containing dimensional
 *                               information of input buffer
 *  @param [in]  bufParamsW   :  Pointer to the structure containing dimensional
 *                               information of twiddle factor buffer
 *  @param [in]  bufParamsY   :  Pointer to the structure containing dimensional
 *                               information of output buffer
 *  @param [in]  pKerInitArgs :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_init_ci(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs);

/*!
 *  @brief This function performs the batched inverse FFT computation using the C7x
 *         radix-4/radix-2 implementation, used when the number of points
 *         is a power of 2. The function declaration conforms to the
 *         declaration of @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                         FFTLIB_F32         *pX,
                                                                         FFTLIB_F32         *pW,
                                                                         FFTLIB_F32         *pY);

/*!
 *  @brief These functions run only the last radix-4/radix-2 stage of the
 *         mixed radix implementation, for 16, 8, 4 and 2 points (C7504) or
 *         32, 16, 8, 4 and 2 points (C71). The function declarations conform
 *         to the declaration of @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec32_ci(FFTLIB_kernelHandle handle,
                                                               FFTLIB_F32         *pX,
                                                               FFTLIB_F32         *pW,
                                                               FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec16_ci(FFTLIB_kernelHandle handle,
                                                               FFTLIB_F32         *pX,
                                                               FFTLIB_F32         *pW,
                                                               FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec8_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32         *pX,
                                                              FFTLIB_F32         *pW,
                                                              FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec4_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32         *pX,
                                                              FFTLIB_F32         *pW,
                                                              FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec2_ci(FFTLIB_kernelHandle handle,
                                                              FFTLIB_F32         *pX,
                                                              FFTLIB_F32         *pW,
                                                              FFTLIB_F32         *pY);

/*!
 *  @brief These functions scale by 1/N and conjugate the input, then run
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixPowOf2_exec_ci or the matching
 *         last-stage function, for power-of-2 numbers of points. The function
 *         declarations conform to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjRadixPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                             FFTLIB_F32         *pX,
                                                                             FFTLIB_F32         *pW,
                                                                             FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec32_ci(FFTLIB_kernelHandle handle,
                                                                   FFTLIB_F32         *pX,
                                                                   FFTLIB_F32         *pW,
                                                                   FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec16_ci(FFTLIB_kernelHandle handle,
                                                                   FFTLIB_F32         *pX,
                                                                   FFTLIB_F32         *pW,
                                                                   FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec8_ci(FFTLIB_kernelHandle handle,
                                                                  FFTLIB_F32         *pX,
                                                                  FFTLIB_F32         *pW,
                                                                  FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec4_ci(FFTLIB_kernelHandle handle,
                                                                  FFTLIB_F32         *pX,
                                                                  FFTLIB_F32         *pW,
                                                                  FFTLIB_F32         *pY);
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_conjExec2_ci(FFTLIB_kernelHandle handle,
                                                                  FFTLIB_F32         *pX,
                                                                  FFTLIB_F32         *pW,
                                                                  FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the batched inverse FFT computation using the natural C implementation. The
 *         function declaration conforms to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_cn(FFTLIB_kernelHandle handle,
                                               FFTLIB_F32         *pX,
                                               FFTLIB_F32         *pW,
                                               FFTLIB_F32         *pY);

/*!
 * @brief Structure that is reserved for internal use by the kernel
 */
typedef struct {
   /*! @brief Structure holding initialization parameters                     */
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs initArgs;
   /*! @brief Number of points in each channel                              */
   uint32_t numPoints;
   /*! @brief Number of channels in the batch                               */
   uint32_t numChannels;
   /*! @brief Input scale factor 1 / numPoints, set by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init                 */
   float scale;
   /*! @brief Function pointer to point to the right execution variant between
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_cn and
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci.    */
   pFxnFFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec execute;
   /* Mixed-radix stage counts, set by init and used by exec */
   uint32_t numRadix5Stages; /**< \brief Number of radix-5 stages. */
   uint32_t numRadix3Stages; /**< \brief Number of radix-3 stages. */
   uint32_t numRadix4Stages; /**< \brief Number of radix-4 stages. */
   uint32_t numRadix2Stages; /**< \brief Number of radix-2 stages. */
   uint32_t pureRadix5;      /**< \brief 1 if numPoints is a power of 5, else 0. */
   uint32_t pureRadix3;      /**< \brief 1 if numPoints is a power of 3, else 0. */

   /* Radix-4/2 bit reversal */
   uint32_t numBitRevGrps;   /**< \brief Number of radix-4/2 sub-FFTs reversed in the last stage, across all channels. */
   uint32_t bitRevPoints;    /**< \brief Number of points in each radix-4/2 sub-FFT. */

   /* Radix-5 digit reversal */
   uint32_t r5Sa2IterCnt;    /**< \brief Iteration count for SA2. */

   /* Radix-3 digit reversal */
   uint32_t r3Sa1IterCnt;    /**< \brief Iteration count for SA1. */

   /*! @brief Array to store the configuration prepared by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_init_ci that
    *         will be retrieved and used by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_radixNonPowOf2_exec_ci     */
   uint8_t bufPblock[FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_PBLOCK_SIZE];
} FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs;

#ifdef __cplusplus
}
#endif

#endif /* FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_PRIV_H_ */
