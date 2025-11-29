#include "hashset.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static const int initialSizeOfVector = 4;

void HashSetNew(hashset *h, int elemSize, int numBuckets,
		HashSetHashFunction hashfn, HashSetCompareFunction comparefn, HashSetFreeFunction freefn)
{
	assert(h != NULL);
	assert(elemSize > 0);
	assert(numBuckets > 0);
	assert(hashfn != NULL);
	assert(comparefn != NULL);

	h->arraySize = numBuckets;
	h->elemSize = elemSize;
	h->loglen = 0;
	h->comparefn = comparefn;
	h->freefn = freefn;
	h->hashfn = hashfn;

	h->array = malloc(sizeof(vector) * (size_t)numBuckets);
	assert(h->array != NULL);

	for(int i=0; i < numBuckets; i++){
		vector* curr = &h->array[i];
		VectorNew(curr, elemSize, freefn, initialSizeOfVector);
	}
}

void HashSetDispose(hashset *h)
{
	assert(h != NULL);
	
	for(int i=0; i < h->arraySize; i++){
		VectorDispose(&h->array[i]);
	}

	free(h->array);

	h->array = NULL;
	h->arraySize = 0;
	h->comparefn = NULL;
	h->elemSize = 0;
	h->freefn = NULL;
	h->hashfn = NULL;
	h->loglen = 0;
}

int HashSetCount(const hashset *h)
{
	assert(h != NULL);
	return h->loglen;
}

void HashSetMap(hashset *h, HashSetMapFunction mapfn, void *auxData)
{
	assert(h != NULL);
	assert(mapfn != NULL);

	for(int i = 0; i < h->arraySize; i++){
		vector* vect = &h->array[i];
		VectorMap(vect, mapfn, auxData);
	}
}

static const int notFound = -1;

void HashSetEnter(hashset *h, const void *elemAddr)
{
	assert(h != NULL);
	assert(elemAddr != NULL);

	int idx = h->hashfn(elemAddr, h->arraySize);
	assert(idx >= 0 && idx < h->arraySize);

	vector* vect = &h->array[idx];

	int pos = VectorSearch(vect, elemAddr, h->comparefn, 0, false);

	if (pos != notFound) {
        VectorReplace(vect, elemAddr, pos);
    } else {
        VectorAppend(vect, elemAddr);
        h->loglen++;
    }
}

void *HashSetLookup(const hashset *h, const void *elemAddr)
{ 
	assert(h != NULL);
	assert(elemAddr != NULL);

	int idx = h->hashfn(elemAddr, h->arraySize);
	assert(idx >= 0 && idx < h->arraySize);

	vector* vect = &h->array[idx];
	int position = VectorSearch(vect, elemAddr, h->comparefn, 0, false);

	if(position == notFound){
		return NULL;
	}

	return VectorNth(vect, position);
}
