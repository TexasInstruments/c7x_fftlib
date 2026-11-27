// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_H_
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32FC_H_ 1

#include "../../common/FFTLIB_types.h"

// clang-format off
/*!
 * @defgroup FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc
 * @brief Kernel for computing 32-bit floating-point batched IFFT
 * @details
 *        - The size of data is required to be of the form 2^a x 3^b x 5^c (any combination of powers of 2, 3 and 5).
 *        - The size supports a power of 5 up to 5^10 for a pure power of 5 and 5^9 otherwise.
 *        - The size supports a power of 3 up to 3^10 for a pure power of 3 and 3^9 otherwise.
 *        - The kernel requires application to provide a pre-generated
 *          twiddle factors along with the input data.
 * @ingroup  FFT_C7X
 * @{
 */
// clang-format on

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Structure containing the parameters for batched inverse FFT computation
 */
typedef struct {
   /** @brief Variant of the function refer to @ref FFTLIB_FUNCTION_STYLE */
   int8_t funcStyle;
   /** @brief Number of complex points in each channel */
   uint32_t numPoints;
   /** @brief Number of channels (FFTs) in the batch */
   uint32_t numChannels;
} FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs;

/**
 *  @brief        This is a query function to calculate the size of internal
 *                handle
 *  @param [in]   pKerInitArgs  : Pointer to structure holding init
 * parameters
 *  @return       Size of the buffer in bytes
 *  @remarks      Application is expected to allocate buffer of the requested
 *                size and provide it as input to other functions requiring
 * it.
 */
int32_t
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_getHandleSize(FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function should be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec function is called.
 * This function takes care of any one-time operations such as setting up the
 * configuration for the streaming engine. The results of these operations are
 * stored in the handle.
 *
 *  @param [in]  handle       :  Active handle to the kernel
 *  @param [in]  bufParamsX   :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW   :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsY   :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  pKerInitArgs :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Application is expected to provide a valid handle.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init(FFTLIB_kernelHandle                                    handle,
                                            const FFTLIB_bufParams1D_t                            *bufParamsX,
                                            const FFTLIB_bufParams1D_t                            *bufParamsW,
                                            const FFTLIB_bufParams1D_t                            *bufParamsY,
                                            const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init, and this function
 *               must be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init is called.
 *
 *  @param [in]  handle       :  Active handle to the kernel
 *  @param [in]  bufParamsX   :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW   :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsY   :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  pKerInitArgs :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init_checkParams(
    FFTLIB_kernelHandle                                    handle,
    const FFTLIB_bufParams1D_t                            *bufParamsX,
    const FFTLIB_bufParams1D_t                            *bufParamsW,
    const FFTLIB_bufParams1D_t                            *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function is the main kernel compute function.
 *
 *  @details     Please refer to details under
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Before calling this function, application is expected to
 * call
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_init and
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_checkParams
 * functions. This ensures resource configuration and error checks are done
 * only once for several invocations of this function.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec(FFTLIB_kernelHandle handle,
                                            FFTLIB_F32 *restrict pX,
                                            FFTLIB_F32 *restrict pW,
                                            FFTLIB_F32 *restrict pY);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec, and this function
 *               must be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec is called.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                      const FFTLIB_F32 *restrict pX,
                                                                      const FFTLIB_F32 *restrict pW,
                                                                      const FFTLIB_F32 *restrict pY);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
