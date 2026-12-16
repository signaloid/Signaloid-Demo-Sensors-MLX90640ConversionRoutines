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

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <uxhw.h>
#include <time.h>
#include "MLX90640_API.h"
#include "utilities.h"
#include "common.h"
#include "kernel.h"

#ifdef NO_OS_AVAILABLE

void
returnZeroNoOS(void);
#endif

static uint16_t eeData[kMLX90640ConstantEEDataBufferSize];
float           mlx90640To[kMLX90640ConstantFrameBufferSize];
paramsMLX90640  mlx90640Params = { 0 };

int
main(int argc, char *  argv[])
{
	CommandLineArguments        arguments;
	double *                    monteCarloOutputSamples = NULL;
	clock_t                     start               = 0;
	clock_t                     end                 = 0;
	double                      cpuTimeInSeconds    = 0.0;
	double                      outputVariables[kOutputVariableIndexMax] = { 0 };
	const char *                applicationDescription = "MLX90640 Sensor Conversion Routines - Signaloid Version";
	const char *                outputVariableNames[kOutputVariableIndexMax] = {
		[kOutputVariableIndexFirstOutput] = "Pixel 400",
	};
	const char *                outputVariableDescriptions[kOutputVariableIndexMax] = {
		[kOutputVariableIndexFirstOutput] = "Temperature of Pixel 400",
	};
	kOutputVariableTypeIndex    outputVariableTypes[kOutputVariableIndexMax] = {
		[kOutputVariableIndexFirstOutput] = kOutputVariableTypeDistribution,
	};

	/*
	 *	Get command-line arguments.
	 */
	if (getCommandLineArguments(argc, argv, &arguments))
	{
		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Load ee data from sensor.
	 */
	if (readUint16DataFromCSV(eeData, 0, kMLX90640ConstantEEDataBufferSize, arguments.eeDataPath) < kMLX90640ConstantEEDataBufferSize)
	{
		fprintf(stderr, "Error in reading sensor ee data\n");
		exit(EXIT_FAILURE);
	}

	/*
	 *	Load the raw data frames before the timed region, so that file I/O is
	 *	not timed. The conversion routines need to process at least 2 sub-pages.
	 */
	arguments.kernelParameters.numberOfRawDataFrames = loadRawDataFrames(
		arguments.rawDataPath,
		&arguments.kernelParameters.rawDataFrames
	);

	if (arguments.kernelParameters.numberOfRawDataFrames < 2)
	{
		fprintf(stderr, "Error in reading sensor raw data %s \n", arguments.rawDataPath);
		exit(EXIT_FAILURE);
	}

	arguments.kernelParameters.sensorParameters = &mlx90640Params;

	/*
	 *	MonteCarlo output samples are used even in the UxHw use case to store
	 *	the result of the single distributional evaluation.
	 */
	monteCarloOutputSamples =
		(double *) checkedMalloc(
			arguments.common.numberOfMonteCarloIterations * sizeof(double),
			__FILE__,
			__LINE__
		);

	/*
	 *	Start timing.
	 */
	if (arguments.common.isTimingEnabled)
	{
		start = clock();
	}

	/*
	 *	Extract parameters.
	 */
	if (MLX90640_ExtractParameters(eeData, &mlx90640Params))
	{
		fprintf(stderr, "Error in extracting parameters from EE\n");
		exit(EXIT_FAILURE);
	}

	/*
	 *	Dispatch to the mode-specific kernel. The Monte Carlo loop lives
	 *	inside `MLX90640CalculateOutputMonteCarlo`; UxHw mode runs a single
	 *	distributional evaluation inside `MLX90640CalculateOutputUxHw`.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		MLX90640CalculateOutputMonteCarlo(&arguments.kernelParameters, arguments.common.numberOfMonteCarloIterations, outputVariables, monteCarloOutputSamples);

		/*
		 *	If not doing UxHw version, then approximate the cost of the third phase of
		 *	Monte Carlo (post-processing), by calculating the mean and variance.
		 */
		(void) calculateMeanAndVarianceOfDoubleSamples(monteCarloOutputSamples, arguments.common.numberOfMonteCarloIterations);
	}
	else
	{
		MLX90640CalculateOutputUxHw(&arguments.kernelParameters, outputVariables, monteCarloOutputSamples);
	}

	/*
	 *	Stop timing.
	 */
	if (arguments.common.isTimingEnabled)
	{
		end                 = clock();
		cpuTimeInSeconds    = ((double) (end - start)) / CLOCKS_PER_SEC;
	}

	/*
	 *	Print the results (either in JSON or standard output format).
	 */
	if (arguments.common.isOutputJSONMode)
	{
		printJSONFormattedOutput(
			&arguments.common,
			monteCarloOutputSamples,
			outputVariables,
			outputVariableNames,
			kOutputVariableIndexMax,
			applicationDescription,
			outputVariableTypes
		);
	}
	else
	{
		printHumanConsumableOutput(
			&arguments.common,
			kOutputVariableIndexMax,
			outputVariables,
			outputVariableNames,
			outputVariableDescriptions,
			monteCarloOutputSamples,
			outputVariableTypes
		);
	}

	/*
	 *	Print timing result.
	 */
	if (arguments.common.isTimingEnabled)
	{
		printf("\nCPU time used: %" SignaloidParticleModifier "lf seconds\n", cpuTimeInSeconds);
	}

	/*
	 *	Save Monte carlo outputs in an output file.
	 *	Free dynamically-allocated memory.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		saveMonteCarloDoubleDataToDataDotOutFile(
			monteCarloOutputSamples,
			(uint64_t) (cpuTimeInSeconds * 1000000),
			arguments.common.numberOfMonteCarloIterations
		);
	}
	free(monteCarloOutputSamples);
	free(arguments.kernelParameters.rawDataFrames);

#ifdef NO_OS_AVAILABLE
	returnZeroNoOS();
#else

	return 0;

#endif
}
