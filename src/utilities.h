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

#include <stdlib.h>
#include <stdbool.h>
#include <inttypes.h>
#include "common.h"
#include "kernel.h"


typedef struct CommandLineArguments
{
	CommonCommandLineArguments  common;
	KernelParameters            kernelParameters;
	char                        eeDataPath[kCommonConstantMaxCharsPerFilepath];
	char                        rawDataPath[kCommonConstantMaxCharsPerFilepath];
} CommandLineArguments;

/**
 *	@brief	Print out command line usage.
 */
void
printUsage(void);

/**
 *	@brief	Get command line arguments.
 *
 *	@param	argc		: argument count from main()
 *	@param	argv		: argument vector from main()
 *	@param	arguments	: Pointer to struct to store arguments
 *	@return			: `kCommonConstantSuccess` if successful, else `kCommonConstantError`
 */
CommonConstantReturnType
getCommandLineArguments(int argc, char *  argv[], CommandLineArguments *  arguments);

#ifdef NO_OS_AVAILABLE

/**
 *	@brief	Set the hard-coded command-line arguments used by the no-OS build.
 *
 *		This is the single place to change the configuration that no-OS
 *		runs use, since those runs cannot be given command-line arguments.
 *		Fields not set here keep the values from
 *		`setDefaultCommandLineArguments()`.
 *
 *	@param	arguments	: command-line arguments pointer.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful,
 *					else `kCommonConstantReturnTypeError`.
 */
CommonConstantReturnType
setNoOSCommandLineArguments(CommandLineArguments * arguments);
#endif

/**
 *	@brief	Set the default values for the command-line arguments.
 *
 *	@param	arguments	: command-line arguments pointer.
 */
void
setDefaultCommandLineArguments(CommandLineArguments * arguments);

/**
 *	@brief	Read raw uint16 adc data from file. Like read(2), returns number of elements read or -1 on failure.
 *
 *	@param	dest			: destination of data
 *	@param	line			: line of CSV file with raw data
 *	@param	maxLen			: maximum length of uint16 values in csv line
 *	@param	filename		: raw data csv file path
 *	@return	int			: number of values read if successful, else -1
 */
int
readUint16DataFromCSV(uint16_t * dest, int line, int maxLen, const char *  filename);

/**
 *	@brief	Load all raw data frames of a CSV file into memory, one frame per
 *		line, reading lines with `readUint16DataFromCSV()` until a line
 *		cannot be read. The frames are read one at a time into a single
 *		buffer that is copied after each read, so a line with fewer than
 *		`kMLX90640ConstantRawFrameBufferSize` values keeps the remaining
 *		values of the previous frame.
 *
 *	@param	filename	: Raw data CSV file path.
 *	@param	frames		: Receives the frames, `kMLX90640ConstantRawFrameBufferSize`
 *				  values each, allocated with `malloc()` (`NULL` if there are none).
 *				  The caller frees it.
 *	@return	size_t		: Number of frames loaded.
 */
size_t
loadRawDataFrames(const char * filename, uint16_t * * frames);
