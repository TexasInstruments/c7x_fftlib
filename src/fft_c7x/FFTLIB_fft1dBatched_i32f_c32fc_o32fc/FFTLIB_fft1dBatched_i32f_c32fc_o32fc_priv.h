// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_FFT1DBATCHED_I32F_C32FC_O32FC_PRIV_H_
#define FFTLIB_FFT1DBATCHED_I32F_C32FC_O32FC_PRIV_H_ 1

#include "../FFTLIB_fft1dBatched_i32fc_c32fc_o32fc/FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_priv.h"
#include "FFTLIB_fft1dBatched_i32f_c32fc_o32fc.h"

/*!
 * @brief Macro to define the size of bufPblock array of
 *        @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs structure.
 *
 */
#define FFTLIB_FFT1DBATCHED_I32F_C32FC_O32FC_PBLOCK_SIZE (7 * SE_PARAM_SIZE)

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief This is a function pointer type that conforms to the
 *         declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci,
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_nonPowOf2_exec_ci,
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_small_exec_ci,
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci,
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_nonPowOf2_exec_ci,
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_small_exec_ci
 *         and @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_cn.
 */
typedef FFTLIB_STATUS (*pFxnFFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec)(FFTLIB_kernelHandle handle,
                                                                       FFTLIB_F32 *restrict pX,
                                                                       FFTLIB_F32 *restrict pW,
                                                                       FFTLIB_F32 *restrict pXFFT,
                                                                       FFTLIB_F32 *restrict pSf,
                                                                       FFTLIB_F32 *restrict pY);

/*!
 *  @brief This function is the initialization function for the C7x
 *         implementation of the kernel. The function declaration conforms
 *         to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init.
 *
 *  @details This function initializes the N/2-point complex FFT handle and
 *           determines the configuration for the streaming engine used by
 *           the split-factor post processing. The configuration is saved in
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
FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_ci(FFTLIB_kernelHandle                                  handle,
                                             const FFTLIB_bufParams1D_t                          *bufParamsX,
                                             const FFTLIB_bufParams1D_t                          *bufParamsW,
                                             const FFTLIB_bufParams1D_t                          *bufParamsXFFT,
                                             const FFTLIB_bufParams1D_t                          *bufParamsSf,
                                             const FFTLIB_bufParams1D_t                          *bufParamsY,
                                             const FFTLIB_fft1dBatched_i32f_c32fc_o32fc_InitArgs *pKerInitArgs);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with full spectrum output
 *         (outmode 1) using the C7x implementation for sizes where
 *         bins 1 to N/2 - 1 fit in full vectors.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                               FFTLIB_F32         *pX,
                                                                               FFTLIB_F32         *pW,
                                                                               FFTLIB_F32         *pXFFT,
                                                                               FFTLIB_F32         *pSf,
                                                                               FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with full spectrum output
 *         (outmode 1) using the C7x implementation for sizes with
 *         full vectors and a partial last vector.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_nonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                                  FFTLIB_F32         *pX,
                                                                                  FFTLIB_F32         *pW,
                                                                                  FFTLIB_F32         *pXFFT,
                                                                                  FFTLIB_F32         *pSf,
                                                                                  FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with full spectrum output
 *         (outmode 1) using the C7x implementation for sizes where
 *         N/2 is shorter than one vector.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_small_exec_ci(FFTLIB_kernelHandle handle,
                                                                              FFTLIB_F32         *pX,
                                                                              FFTLIB_F32         *pW,
                                                                              FFTLIB_F32         *pXFFT,
                                                                              FFTLIB_F32         *pSf,
                                                                              FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with half spectrum output
 *         (outmode 0) using the C7x implementation for sizes where
 *         bins 1 to N/2 - 1 fit in full vectors.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                               FFTLIB_F32         *pX,
                                                                               FFTLIB_F32         *pW,
                                                                               FFTLIB_F32         *pXFFT,
                                                                               FFTLIB_F32         *pSf,
                                                                               FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with half spectrum output
 *         (outmode 0) using the C7x implementation for sizes with
 *         full vectors and a partial last vector.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_nonPowOf2_exec_ci(FFTLIB_kernelHandle handle,
                                                                                  FFTLIB_F32         *pX,
                                                                                  FFTLIB_F32         *pW,
                                                                                  FFTLIB_F32         *pXFFT,
                                                                                  FFTLIB_F32         *pSf,
                                                                                  FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation with half spectrum output
 *         (outmode 0) using the C7x implementation for sizes where
 *         N/2 is shorter than one vector.
 *         The function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_small_exec_ci(FFTLIB_kernelHandle handle,
                                                                              FFTLIB_F32         *pX,
                                                                              FFTLIB_F32         *pW,
                                                                              FFTLIB_F32         *pXFFT,
                                                                              FFTLIB_F32         *pSf,
                                                                              FFTLIB_F32         *pY);

/*!
 *  @brief This function is the main compute function, and performs
 *         the real to complex FFT computation using the natural C
 *         implementation. The function declaration conforms to the
 *         declaration of @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [in]  pXFFT       : Pointer to temp. buffer with FFT of input data
 *  @param [in]  pSf         : Pointer to buffer with split factors
 *  @param [out] pY          : Pointer to buffer with output data
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_cn(FFTLIB_kernelHandle handle,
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
   FFTLIB_fft1dBatched_i32f_c32fc_o32fc_InitArgs initArgs;
   /*! @brief Number of points in each channel                              */
   uint32_t numPoints;
   /*! @brief Number of channels in the batch                               */
   uint32_t numChannels;
   /*! @brief Number of full vectors in numPoints / 2                        */
   uint32_t SEBlocks;
   /*! @brief Number of output points per channel                            */
   uint32_t numPointsOut;
   /*! @brief Number of points left after the full vectors                   */
   uint32_t rem;
   /*! @brief First point of the partial vector                              */
   uint32_t baseBin;
   /*! @brief Function pointer to point to the right execution variant between
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec_cn,
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci,
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_nonPowOf2_exec_ci,
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_small_exec_ci,
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci,
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_nonPowOf2_exec_ci and
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_small_exec_ci.    */
   pFxnFFTLIB_fft1dBatched_i32f_c32fc_o32fc_exec execute;
   /*! @brief Handle of the batched N/2-point complex FFT computed by
    *         @ref FFTLIB_fft1dBatched_i32fc_c32fc_o32fc                  */
   FFTLIB_fft1dBatched_i32fc_c32fc_o32fc_PrivArgs fftPrivArgs;
   /*! @brief Array to store the configuration prepared by
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_init_ci that
    *         will be retrieved and used by
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_fullSpectrum_powOf2_exec_ci and
    *         @ref FFTLIB_fft1dBatched_i32f_c32fc_o32fc_halfSpectrum_powOf2_exec_ci     */
   uint8_t bufPblock[FFTLIB_FFT1DBATCHED_I32F_C32FC_O32FC_PBLOCK_SIZE];
} FFTLIB_fft1dBatched_i32f_c32fc_o32fc_PrivArgs;

#ifdef __cplusplus
}
#endif

#endif /* FFTLIB_FFT1DBATCHED_I32F_C32FC_O32FC_PRIV_H_ */
