/*
 *	Copyright (c) 2023-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "MLX90640_API.h"

#define kMLX90640ConstantEmissivityDistributionLowerBound   (0.93)
#define kMLX90640ConstantEmissivityDistributionUpperBound   (0.97)

typedef enum
{
	kMLX90640ConstantEEDataBufferSize   = 832,
	kMLX90640ConstantRawFrameBufferSize = 834,
	kMLX90640ConstantFrameBufferSize    = 768, /* 32*24 */
	kMLX90640ConstantFrameWidth         = 32,
	kMLX90640ConstantTaShift            = 8,
} MLX90640Constant;

typedef enum
{
	kOutputVariableIndexFirstOutput = 0,
	kOutputVariableIndexMax,
} OutputVariableIndex;

/**
 *	@brief	Parameters consumed by the kernels. `getCommandLineArguments()` and
 *		`main()` populate it, so the kernels do not depend on the demo's
 *		`CommandLineArguments`.
 */
typedef struct
{
	/*
	 *	Raw data frames, loaded from the raw data CSV file before the timed
	 *	region: `numberOfRawDataFrames` consecutive frames of
	 *	`kMLX90640ConstantRawFrameBufferSize` values each.
	 */
	uint16_t * rawDataFrames;
	/*
	 *	Number of frames in `rawDataFrames`. At least 2, since the
	 *	conversion routines need to process at least 2 sub-pages.
	 */
	size_t                  numberOfRawDataFrames;
	/*
	 *	Parameters of the MLX90640 sensor, extracted from its EEPROM data.
	 */
	const paramsMLX90640 *  sensorParameters;
	/*
	 *	Emissivity of the measured object. Used by the UxHw-mode kernel only:
	 *	the Monte Carlo kernel resamples the emissivity on every iteration.
	 */
	float           emissivity;
	/*
	 *	Enable modeling of the ADC quantization error.
	 */
	bool            modelQuantizationError;
	/*
	 *	Pixel whose calibrated temperature is the output, in [0, 767].
	 */
	unsigned int    pixel;
} KernelParameters;

/**
 *	@brief	Convert a raw data frame to an array of temperatures.
 *
 *	@param	parameters	: Kernel parameters. `parameters->emissivity` is not used.
 *	@param	frameIndex	: Index of the frame in `parameters->rawDataFrames` to convert.
 *	@param	emissivity	: Emissivity of the measured object.
 */
void
MLX90640_calculateOutput(const KernelParameters * parameters, size_t frameIndex, float emissivity);

/**
 *	@brief	Convert all raw frames (all sub-pages) via `MLX90640_calculateOutput` and
 *		return the calibrated temperature of `parameters->pixel`.
 *
 *	@param	parameters	: Kernel parameters. `parameters->pixel` selects the
 *				  returned pixel. `parameters->emissivity` is not used.
 *	@param	emissivity	: Emissivity of the measured object.
 *	@return	double		: Returns the calibrated temperature of `parameters->pixel`.
 */
double
MLX90640CalculatePixelTemperature(const KernelParameters * parameters, float emissivity);

/**
 *	@brief	Resample `*emissivity` from
 *		`UxHwDoubleUniformDist(kMLX90640ConstantEmissivityDistributionLowerBound,
 *		kMLX90640ConstantEmissivityDistributionUpperBound)` (via
 *		`UxHwFloatUniformDist`). Used only by the Monte Carlo-mode kernel
 *		(`mlx90640MonteCarlo`, in `mlx90640-monte-carlo.c`), once per
 *		iteration, matching the original per-iteration resampling loop.
 *
 *	@param	emissivity	: Pointer to the emissivity to overwrite.
 */
void
MLX90640SetEmissivityViaUxHwCall(float * emissivity);

/**
 *	@brief	UxHw-mode calculation kernel. Computes the (single) selected
 *		output using a single distributional evaluation of the MLX90640
 *		conversion routine. Writes the result into `outputVariables` and
 *		`monteCarloOutputSamples[0]`.
 *
 *	@param	parameters		: Kernel parameters.
 *	@param	outputVariables		: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples	: Single-element array for the distributional result.
 *	@return	double			: Returns the calibrated pixel temperature.
 */
double
MLX90640CalculateOutputUxHw(
	const KernelParameters *    parameters,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

/**
 *	@brief	Monte Carlo calculation kernel. Runs
 *		`numberOfMonteCarloIterations` independent evaluations into
 *		`monteCarloOutputSamples`, resampling the emissivity on every
 *		iteration, and computes the (single) selected output. Writes the
 *		result into `outputVariables`.
 *
 *	@param	parameters			: Kernel parameters. `parameters->emissivity` is not used.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations to run.
 *	@param	outputVariables			: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return	double				: Returns the calibrated pixel temperature of the last iteration.
 */
double
MLX90640CalculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);
