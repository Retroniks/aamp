// ----------------------------------------------------------------
// File: radixsorter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RADIXSORTER
#define FRAMEWORK_RADIXSORTER

namespace NFramework
{
	//
	// Raxix Sorter
	//
	class RadixSort
	{
	public:
		RadixSort(int MaxNumValues);
		~RadixSort();
		
		void Sort(float *pInput, int NumValues, int * outputOrder);

	protected:
		unsigned int m_Counter[256];
		unsigned int m_Offset[256];

		float * m_pValueSwap;
		int * m_pOrderSwap;
		int m_MaxNumValues;
	};
}

#endif
