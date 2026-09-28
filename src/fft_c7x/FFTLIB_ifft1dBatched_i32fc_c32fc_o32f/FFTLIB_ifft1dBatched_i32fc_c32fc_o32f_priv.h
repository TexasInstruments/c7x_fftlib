// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_PRIV_H_
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_PRIV_H_ 1

#include "../FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc/FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_priv.h"
#include "FFTLIB_ifft1dBatched_i32fc_c32fc_o32f.h"

/*!
 * @brief Macro to define the size of bufPblock array of
 *        @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_PrivArgs structure.
 *
 */
#define FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_PBLOCK_SIZE (6 * SE_PARAM_SIZE)

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief This is a function pointer type that conforms to the
 *         declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_halfSpectrum_exec_ci,
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_fullSpectrum_exec_ci
 *         and @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_cn.
 */
typedef FFTLIB_STATUS (*pFxnFFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec)(FFTLIB_kernelHandle handle,
                                                                        FFTLIB_F32 *restrict pX,
                                                                        FFTLIB_F32 *restrict pW,
                                                                        FFTLIB_F32 *restrict pXFFT,
                                                                        FFTLIB_F32 *restrict pSf,
                                                                        FFTLIB_F32 *restrict pY);

/*!
 *  @brief This function is the initialization function for the C7x
 *         implementation of the kernel. The function declaration conforms
 *         to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init.
 *
 *  @details This function initializes the N/2-point complex inverse FFT handle
 *           and determines the configuration for the streaming engine used by
 *           the split-factor pre processing. The configuration is saved in
 *           bufPblock array.
 *
 *  @param [in]  handle        :  Active handle to the kernel
 *  @param [in]  bufParamsX    :  Pointer to the structure containing dimensional
 *                                information of input buffer
 *  @param [in]  bufParamsW    :  Pointer to the structure containing dimensional
 *                                information of twiddle factor buffer
 *  @param [in]  bufParamsXFFT :  Pointer to the structure containing dimensional
 *                                information of pXFFT buffer
 *  @param [in]  bufParamsSf   :  Pointer to the structure containing dimensional
 *                                information of split factor buffer
 *  @param [in]  bufParamsY    :  Pointer to the structure containing dimensional
 *                                information of output buffer
 *  @param [in]  pKerInitArgs  :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init_ci(FFTLIB_kernelHandle                                   handle,
                                              const FFTLIB_bufParams1D_t                           *bufParamsX,
                                              const FFTLIB_bufParams1D_t                           *bufParamsW,
                                              const FFTLIB_bufParams1D_t                           *bufParamsXFFT,
                                              const FFTLIB_bufParams1D_t                           *bufParamsSf,
                                              const FFTLIB_bufParams1D_t                           *bufParamsY,
                                              const FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs *pKerInitArgs);

/*!
 *  @brief This function is the main compute function, and performs
 *         the complex to real inverse FFT computation with half spectrum input
 *         (inMode 0) using the C7x implementation.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with the N/2-point complex input
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_halfSpectrum_exec_ci(FFTLIB_kernelHandle handle,
                                                                         FFTLIB_F32         *pX,
                                                                         FFTLIB_F32         *pW,
                                                                         FFTLIB_F32         *pXFFT,
                                                                         FFTLIB_F32         *pSf,
                                                                         FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the complex to real inverse FFT computation with full spectrum input
 *         (inMode 1) using the C7x implementation.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with the N/2-point complex input
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_fullSpectrum_exec_ci(FFTLIB_kernelHandle handle,
                                                                         FFTLIB_F32         *pX,
                                                                         FFTLIB_F32         *pW,
                                                                         FFTLIB_F32         *pXFFT,
                                                                         FFTLIB_F32         *pSf,
                                                                         FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the complex to real inverse FFT computation using the natural C
 *         implementation. The function declaration conforms to the
 *         declaration of @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with the N/2-point complex input
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_cn(FFTLIB_kernelHandle handle,
                                                            FFTLIB_F32         *pX,
                                                            FFTLIB_F32         *pW,
                                                            FFTLIB_F32         *pXFFT,
                                                            FFTLIB_F32         *pSf,
                                                            FFTLIB_F32         *pY);

/*!
 * @brief Structure that is reserved for internal use by the kernel
 */
typedef struct {
   /*! @brief Structure holding initialization parameters                     */
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_InitArgs initArgs;
   /*! @brief Number of points in each channel                              */
   uint32_t numPoints;
   /*! @brief Number of channels in the batch                               */
   uint32_t numChannels;
   /*! @brief Function pointer to point to the right execution variant between
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec_cn,
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_halfSpectrum_exec_ci and
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_fullSpectrum_exec_ci.    */
   pFxnFFTLIB_ifft1dBatched_i32fc_c32fc_o32f_exec execute;
   /*! @brief Handle of the batched N/2-point complex inverse FFT computed by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc                  */
   FFTLIB_ifft1dBatched_i32fc_c32fc_o32fc_PrivArgs fftPrivArgs;
   /*! @brief Array to store the configuration prepared by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_init_ci that
    *         will be retrieved and used by
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_halfSpectrum_exec_ci and
    *         @ref FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_fullSpectrum_exec_ci     */
   uint8_t bufPblock[FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_PBLOCK_SIZE];
} FFTLIB_ifft1dBatched_i32fc_c32fc_o32f_PrivArgs;

#ifdef __cplusplus
}
#endif

#endif /* FFTLIB_IFFT1DBATCHED_I32FC_C32FC_O32F_PRIV_H_ */
