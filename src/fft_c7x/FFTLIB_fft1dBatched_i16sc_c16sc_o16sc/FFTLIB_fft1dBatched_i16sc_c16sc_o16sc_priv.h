// Copyright (C) 2026 Texas Instruments Incorporated
//
// SPDX-License-Identifier: Apache-2.0

#ifndef FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_PRIV_H_
#define FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_PRIV_H_ 1

#include "FFTLIB_fft1dBatched_i16sc_c16sc_o16sc.h"

/*!
 * @brief Macro to define the size of bufPblock array of
 *        @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs structure.
 *
 */
#define FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_PBLOCK_SIZE (13 * SE_PARAM_SIZE)

/*!
 * @brief Smallest dim_x / 2 of the input and output buffers handled by
 *        @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci
 */
#if defined(__C7504__) || defined(__C7524__)
#define FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_MIN_TOTAL_POINTS (64U)
#else
#define FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_MIN_TOTAL_POINTS (128U)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief This is a function pointer type that conforms to the
 *         declaration of
 *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci
 *         and @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_cn.
 */
typedef FFTLIB_STATUS (*pFxnFFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec)(FFTLIB_kernelHandle handle,
                                                                        int16_t *restrict pX,
                                                                        int16_t *restrict pW,
                                                                        int16_t *restrict pY,
                                                                        uint32_t *restrict pShift);

/*!
 *  @brief This function is the initialization function for the C7x
 *         implementation of the kernel. The function declaration conforms
 *         to the declaration of
 *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init.
 *
 *  @details This function determines the configuration for the streaming
 *           engine based on the function call parameters, and the
 *           configuration is saved in bufPblock array. When
 *           @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci runs, it merely
 *           retrieves the configuration from the bufPblock and uses it to set
 *           up the hardware resources.
 *
 *  @param [in]  handle         :  Active handle to the kernel
 *  @param [in]  bufParamsX     :  Pointer to the structure containing dimensional
 *                                 information of input buffer
 *  @param [in]  bufParamsW     :  Pointer to the structure containing dimensional
 *                                 information of twiddle factor buffer
 *  @param [in]  bufParamsY     :  Pointer to the structure containing dimensional
 *                                 information of output buffer
 *  @param [in]  bufParamsShift :  Pointer to the structure containing dimensional
 *                                 information of shift buffer
 *  @param [in]  pKerInitArgs   :  Pointer to the structure holding init parameters
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_ci(FFTLIB_kernelHandle                                   handle,
                                              const FFTLIB_bufParams1D_t                           *bufParamsX,
                                              const FFTLIB_bufParams1D_t                           *bufParamsW,
                                              const FFTLIB_bufParams1D_t                           *bufParamsY,
                                              const FFTLIB_bufParams1D_t                           *bufParamsShift,
                                              const FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs *pKerInitArgs);

/*!
 *  @brief This function is the main compute function, and performs
 *         the FFT computation using the C7x implementation. The function
 *         declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *  @param [in]  pShift      : Pointer to buffer with shift value at every
 *                             stage of FFT
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci(FFTLIB_kernelHandle handle,
                                              int16_t            *pX,
                                              int16_t            *pW,
                                              int16_t            *pY,
                                              uint32_t           *pShift);

/*!
 *  @brief This function is the main compute function, and performs
 *         the FFT computation using the natural C implementation. The
 *         function declaration conforms to the declaration of
 *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec.
 *
 *  @param [in]  handle      : Active handle to the kernel
 *  @param [in]  pX          : Pointer to buffer with input data
 *  @param [in]  pW          : Pointer to buffer with twiddle factors
 *  @param [out] pY          : Pointer to buffer with output data
 *  @param [in]  pShift      : Pointer to buffer with shift value at every
 *                             stage of FFT
 *
 *  @return      Status value indicating success or failure. Refer to @ref FFTLIB_STATUS.
 */
FFTLIB_STATUS
FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_cn(FFTLIB_kernelHandle handle,
                                              int16_t            *pX,
                                              int16_t            *pW,
                                              int16_t            *pY,
                                              uint32_t           *pShift);

/*!
 * @brief Structure that is reserved for internal use by the kernel
 */
typedef struct {
   /*! @brief Structure holding initialization parameters                     */
   FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_InitArgs initArgs;
   /*! @brief Number of points in each channel                              */
   uint32_t numPoints;
   /*! @brief Number of channels in the batch                               */
   uint32_t numChannels;
   /*! @brief Function pointer to point to the right execution variant between
    *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_cn and
    *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci.            */
   pFxnFFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec execute;
   /*! @brief Array to store the configuration prepared by
    *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_init_ci that
    *         will be retrieved and used by
    *         @ref FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_exec_ci             */
   uint8_t bufPblock[FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_PBLOCK_SIZE];
} FFTLIB_fft1dBatched_i16sc_c16sc_o16sc_PrivArgs;

#ifdef __cplusplus
}
#endif

#endif /* FFTLIB_FFT1DBATCHED_I16SC_C16SC_O16SC_PRIV_H_ */
