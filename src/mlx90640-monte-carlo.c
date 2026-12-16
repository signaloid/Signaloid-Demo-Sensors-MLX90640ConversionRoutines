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

#include <stddef.h>
#include "mlx90640-monte-carlo.h"
#include "kernel.h"

double
mlx90640MonteCarlo(
	const KernelParameters *    parameters,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double  pixelTemperature    = 0.0;
	float   emissivity          = parameters->emissivity;

	for (size_t jj = 0; jj < numberOfMonteCarloIterations; jj++)
	{
		/*
		 *	Resample emissivity every iteration, matching the original
		 *	per-iteration loop in main.c.
		 */
		MLX90640SetEmissivityViaUxHwCall(&emissivity);

		pixelTemperature = MLX90640CalculatePixelTemperature(parameters, emissivity);

		monteCarloOutputSamples[jj] = pixelTemperature;
	}

	outputVariables[kOutputVariableIndexFirstOutput] = pixelTemperature;

	return pixelTemperature;
}
