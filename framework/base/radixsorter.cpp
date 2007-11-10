// ----------------------------------------------------------------
// File: radixsorter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/libc.h>
#include "radixsorter.h"

using namespace NFramework;

RadixSort::RadixSort(int MaxNumValues)
{
	m_MaxNumValues = MaxNumValues;
	m_pOrderSwap = new int [MaxNumValues];
	m_pValueSwap = new float [MaxNumValues];
}
RadixSort::~RadixSort()
{
	delete [] m_pOrderSwap;
	delete [] m_pValueSwap;
}

//doesn't sort negative numbers (they are placed last)

//outputOrder should be in order

void RadixSort::Sort(float *input, int numvals, int *outputOrder)
{
	if (numvals > m_MaxNumValues)
		numvals = m_MaxNumValues;

	int a;
	uint8 *c;

	for (int p=0;p<4;++p)
	{
		MemFill((void *)m_Counter, 0, sizeof(int)*256);
		
		for (a=0;a<numvals;++a)
		{
			c=((uint8 *)&input[a])+p;
			m_Counter[*c]++;
		}

		m_Offset[0]=0;
		for (a=1;a<256;++a)
		{
			m_Offset[a]=m_Offset[a-1]+m_Counter[a-1];
		}

		for (a=0;a<numvals;++a)
		{
			c=((uint8 *)&input[a])+p;
			m_pValueSwap[ m_Offset[*c] ]=input[a];
			m_pOrderSwap[m_Offset[*c]]=outputOrder[a];
			//outputOrder[ a ]=m_Offset[*c];

			//outputOrder[a]=m_Offset[*c];

			++m_Offset[*c];
		}
		float * tmp=input;
		input=m_pValueSwap;
		m_pValueSwap=tmp;

		int * tmpi=outputOrder;
		outputOrder=m_pOrderSwap;
		m_pOrderSwap=tmpi;
	}
}
  