// ----------------------------------------------------------------
// File: radixsorter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "radixsorter.h"

using namespace NFramework;

RadixSort::RadixSort(int MaxNumValues)
{
	m_MaxNumVals = MaxNumValues;
	orderSwap = new int [MaxNumValues];
	valueSwap = new float [MaxNumValues];
}
RadixSort::~RadixSort()
{
	delete [] orderSwap;
	delete [] valueSwap;
}

//doesn't sort negative numbers (they are placed last)

//outputOrder should be in order

void RadixSort::sort(float * input, int numvals, int * outputOrder)
{
	if (numvals>maxNumVals)
		numvals=maxNumVals;

	int a;
	BYTE * c;
	for (int p=0;p<4;++p)
	{
		memset((void *)counter,0,sizeof(int)*256);
		
		for (a=0;a<numvals;++a)
		{
			c=((BYTE *)&input[a])+p;
			counter[*c]++;
		}

		offset[0]=0;
		for (a=1;a<256;++a)
		{
			offset[a]=offset[a-1]+counter[a-1];
		}

		for (a=0;a<numvals;++a)
		{
			c=((BYTE *)&input[a])+p;
			valueSwap[ offset[*c] ]=input[a];
			orderSwap[offset[*c]]=outputOrder[a];
			//outputOrder[ a ]=offset[*c];

			//outputOrder[a]=offset[*c];

			++offset[*c];
		}
		float * tmp=input;
		input=valueSwap;
		valueSwap=tmp;

		int * tmpi=outputOrder;
		outputOrder=orderSwap;
		orderSwap=tmpi;
	}
}
  