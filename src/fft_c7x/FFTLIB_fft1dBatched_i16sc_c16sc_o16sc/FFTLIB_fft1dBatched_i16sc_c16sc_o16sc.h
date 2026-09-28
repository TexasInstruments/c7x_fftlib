// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_H_
#define FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_H_ 1

#include "../../common/FFTLIB_types.h"

// clang-format off
/*!
 * @defgroup FFTLIB_fft1dBatched_i16sc_c16sc_o16sc  FFTLIB_fft1dBatched_i16sc_c16sc_o16sc
 * @brief Kernel for computing batched 16-bit integer FFT
 *
 * @details
 *      - The size of data is required to be a power of 2.
 *      - The kernel requires application to provide a pre-generated
 *        twiddle factors along with the input data.
 * @ingroup  FFT_C7X
 * @{
 */
// clang-format on

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Structure containing the parameters for batched FFT computation
 */
typedef struct {
   /** @brief Variant of the function refer to @ref FFTLIB_FUNCTION_STYLE */
   int8_t funcStyle;
   /** @brief Number of complex points in each channel */
   uint32_t numPoints;
   /** @brief Number of channels (FFTs) in the batch */
   uint32_t numChannels;
} FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs;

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
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_getHandleSize(FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function should be called before the
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec function is called.
 * This function takes care of any one-time operations such as setting up the
 * configuration for the streaming engine. The results of these operations are
 * stored in the handle.
 *
 *  @param [in]  handle         :  Active handle to the kernel
 *  @param [in]  bufParamsX     :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW     :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsY     :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  bufParamsShift :  Pointer to the structure containing
 * dimensional information of shift buffer
 *  @param [in]  pKerInitArgs   :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Application is expected to provide a valid handle.
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init(FFTLIB_kernelHandle                                   handle,
                                           const FFTLIB_bufParams1D_t                           *bufParamsX,
                                           const FFTLIB_bufParams1D_t                           *bufParamsW,
                                           const FFTLIB_bufParams1D_t                           *bufParamsY,
                                           const FFTLIB_bufParams1D_t                           *bufParamsShift,
                                           const FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init, and this function
 *               must be called before the
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init is called.
 *
 *  @param [in]  handle         :  Active handle to the kernel
 *  @param [in]  bufParamsX     :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW     :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsY     :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  bufParamsShift :  Pointer to the structure containing
 * dimensional information of shift buffer
 *  @param [in]  pKerInitArgs   :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_checkParams(
    FFTLIB_kernelHandle                                   handle,
    const FFTLIB_bufParams1D_t                           *bufParamsX,
    const FFTLIB_bufParams1D_t                           *bufParamsW,
    const FFTLIB_bufParams1D_t                           *bufParamsY,
    const FFTLIB_bufParams1D_t                           *bufParamsShift,
    const FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs);

/**
 *  @brief       This function is the main kernel compute function.
 *
 *  @details     Please refer to details under
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *  @param [in]  pShift      : Pointer to buffer with shift value at every
 *                             stage of FFT
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Before calling this function, application is expected to
 * call
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init and
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_checkParams
 * functions. This ensures resource configuration and error checks are done
 * only once for several invocations of this function.
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec(FFTLIB_kernelHandle handle,
                                           int16_t *restrict pX,
                                           int16_t *restrict pW,
                                           int16_t *restrict pY,
                                           uint32_t *restrict pShift);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec, and this function
 *               must be called before the
 *               @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec is called.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *  @param [in]  pShift      : Pointer to buffer with shift value at every
 *                             stage of FFT
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                     const int16_t *restrict pX,
                                                                     const int16_t *restrict pW,
                                                                     const int16_t *restrict pY,
                                                                     const uint32_t *restrict pShift);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
