// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_H_
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_H_ 1

#include "../../common/FFTLIB_types.h"

/*!
 * @defgroup FFTLIB_ifft1dBatched_i32fc_c32fc_o32f FFTLIB_ifft1dBatched_i32fc_c32fc_o32f
 * @brief Kernel for computing 32-bit floating-point complex to real IFFT
 *
 * @details
 *          - The kernel performs IFFT of an N-point complex sequence using
 *            N/2-point complex IFFT to output a real sequence,
 *            which saves compute time
 *          - The size of data is required to be even, with size/2 of the form 2^a x 3^b x 5^c
 *            (any combination of powers of 2, 3 and 5).
 *          - The size supports a power of 5 up to 5^10 if size/2 is a pure power of 5 and 5^9 otherwise.
 *          - The size supports a power of 3 up to 3^10 if size/2 is a pure power of 3 and 3^9 otherwise.
 *          - The kernel requires application to provide a pre-generated
 *            twiddle factors along with the input data.
 *          - The kernel requires application to provide a pre-generated
 *            split factors along with the input data.
 *          - The kernel takes in a inMode flag, which determines the
 *            number of input samples - full or half spectrum (N or N/2 + 1).
 * @ingroup  FFT_C7X
 */
/** @{ */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Structure containing the parameters for batched complex to real inverse FFT computation
 */
typedef struct {
   /** @brief Variant of the function refer to @ref FFTLIB_FUNCTION_STYLE */
   int8_t funcStyle;
   /** @brief Number of real points in each channel */
   uint32_t numPoints;
   /** @brief Number of channels (FFTs) in the batch */
   uint32_t numChannels;
   /** @brief Input spectrum: 0 for half (N/2 + 1 points), 1 for full (N points) */
   uint8_t inMode;
} FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs;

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
FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_getHandleSize(FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs *pKerInitArgs);

/**
 *  @brief       This function should be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec function is called.
 * This function takes care of any one-time operations such as setting up the
 * configuration for the streaming engine. The results of these operations are
 * stored in the handle.
 *
 *  @param [in]  handle        :  Active handle to the kernel
 *  @param [in]  bufParamsX    :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW    :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsXFFT :  Pointer to the structure containing
 * dimensional information of pXFFT buffer
 *  @param [in]  bufParamsSf   :  Pointer to the structure containing
 * dimensional information of split factor buffer
 *  @param [in]  bufParamsY    :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  pKerInitArgs  :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Application is expected to provide a valid handle.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init(FFTLIB_kernelHandle                                   handle,
                                           const FFTLIB_bufParams1D_t                           *bufParamsX,
                                           const FFTLIB_bufParams1D_t                           *bufParamsW,
                                           const FFTLIB_bufParams1D_t                           *bufParamsXFFT,
                                           const FFTLIB_bufParams1D_t                           *bufParamsSf,
                                           const FFTLIB_bufParams1D_t                           *bufParamsY,
                                           const FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs *pKerInitArgs);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init, and this function
 *               must be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init is called.
 *
 *  @param [in]  handle        :  Active handle to the kernel
 *  @param [in]  bufParamsX    :  Pointer to the structure containing
 * dimensional information of input buffer
 *  @param [in]  bufParamsW    :  Pointer to the structure containing
 * dimensional information of twiddle factor buffer
 *  @param [in]  bufParamsXFFT :  Pointer to the structure containing
 * dimensional information of pXFFT buffer
 *  @param [in]  bufParamsSf   :  Pointer to the structure containing
 * dimensional information of split factor buffer
 *  @param [in]  bufParamsY    :  Pointer to the structure containing
 * dimensional information of output buffer
 *  @param [in]  pKerInitArgs  :  Pointer to the structure holding init
 * parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init_checkParams(
    FFTLIB_kernelHandle                                   handle,
    const FFTLIB_bufParams1D_t                           *bufParamsX,
    const FFTLIB_bufParams1D_t                           *bufParamsW,
    const FFTLIB_bufParams1D_t                           *bufParamsXFFT,
    const FFTLIB_bufParams1D_t                           *bufParamsSf,
    const FFTLIB_bufParams1D_t                           *bufParamsY,
    const FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs *pKerInitArgs);

/**
 *  @brief       This function is the main kernel compute function.
 *
 *  @details     Please refer to details under
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with the N/2-point complex input
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     Before calling this function, application is expected to
 * call
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init and
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_checkParams
 * functions. This ensures resource configuration and error checks are done
 * only once for several invocations of this function.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec(FFTLIB_kernelHandle handle,
                                                         FFTLIB_F32 *restrict pX,
                                                         FFTLIB_F32 *restrict pW,
                                                         FFTLIB_F32 *restrict pXFFT,
                                                         FFTLIB_F32 *restrict pSf,
                                                         FFTLIB_F32 *restrict pY);

/**
 *  @brief       This function checks the validity of the parameters passed
 * to
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec function. This
 *               function is called with the same parameters as the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec, and this function
 *               must be called before the
 *               @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec is called.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with the N/2-point complex input
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 *
 *  @remarks     None
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_checkParams(FFTLIB_kernelHandle handle,
                                                                     const FFTLIB_F32 *restrict pX,
                                                                     const FFTLIB_F32 *restrict pW,
                                                                     const FFTLIB_F32 *restrict pXFFT,
                                                                     const FFTLIB_F32 *restrict pSf,
                                                                     const FFTLIB_F32 *restrict pY);

/*! @brief Generate split factors for complex-to-real batched IFFT.
 *  @param [out] pSFactor  Pointer to buffer where split factors are stored
 *  @param [in]  numPoints FFT size
 */
void ifft_c2r_split_factor_gen(FFTLIB_F32 *pSFactor, int32_t numPoints);
/*! @brief Generate twiddle factors for complex-to-real batched IFFT.
 *  @param [out] pW        Pointer to buffer where twiddle factors are stored
 *  @param [in]  numPoints FFT size
 */
void ifft_c2r_tw_gen(FFTLIB_F32 *pW, int32_t numPoints);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
