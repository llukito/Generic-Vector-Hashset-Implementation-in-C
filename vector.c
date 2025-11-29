#include "vector.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static const int defaultInitialAllocation = 10;

void VectorNew(vector *v, int elemSize, VectorFreeFunction freeFn, int initialAllocation)
{
    assert(v != NULL);
    assert(elemSize > 0);
    assert(initialAllocation >= 0);

    // intialAllocation can be 0, that's when we choose our default one
    if(initialAllocation == 0){
        initialAllocation = defaultInitialAllocation;
    }

    // makes sure it does not overflow and is done as convention
    size_t bytes = (size_t)elemSize * (size_t)initialAllocation;
    v->data = malloc(bytes);
    assert(v->data != NULL);

    v->capacity = initialAllocation;
    v->growth = initialAllocation;
    v->loglen = 0;
    v->elemSize = elemSize;
    // freeFn can be null btw
    v->freeVector = freeFn;
}

void VectorDispose(vector *v)
{
    assert(v != NULL);

    void* data = v->data;
    int loglen = v->loglen;
    int elemSize = v->elemSize;
    VectorFreeFunction freeFn = v->freeVector;

    // free elements of vector if it needs to
    if(freeFn != NULL && data != NULL){
        for(int i=0; i<loglen; i++){
            void* curr = (char*)data + (size_t)elemSize * (size_t)i; // size_t avoids overflow
            freeFn(curr);
        }
    }

    // free actual vector
    free(data);

    // get variables to their empty meanings
    v->data = NULL;
    v->capacity = 0;
    v->elemSize = 0;
    v->freeVector = NULL;
    v->growth = 0;
    v->loglen = 0;
}

int VectorLength(const vector *v)
{ 
    assert(v != NULL);
    return v->loglen;
}

void *VectorNth(const vector *v, int position)
{   
    assert(v != NULL);
    assert(position >= 0 && position < v->loglen);

    void* result = (char*)v->data + (size_t)v->elemSize * (size_t)position;
    return result;
}

void VectorReplace(vector *v, const void *elemAddr, int position)
{
    assert(v != NULL);
    assert(elemAddr != NULL);
    void* slot = VectorNth(v, position);

    // it may not need to be custom freed
    if (v->freeVector != NULL) {
        v->freeVector(slot);
    }

    memcpy(slot, elemAddr, v->elemSize);
}

/*
 * This function is used when loglen reaches capactiy,
 * that's when we grow capacity with growth rate and
 * realloc our data. Here we use tmp, which is so 
 * important, cause if it fails, then we assign NULL
 * to v->data, and then we have memory leak
*/

static void growData(vector* v){
    assert(v != NULL);
    if (v->capacity == 0) {
        v->capacity = v->growth > 0 ? v->growth : 10;
    } else {
        v->capacity *= 2; 
    }
    void* tmp = realloc(v->data, (size_t)v->capacity * (size_t)v->elemSize);
    assert(tmp != NULL);
    v->data = tmp;
}

void VectorInsert(vector *v, const void *elemAddr, int position)
{
    assert(v != NULL);
    assert(elemAddr != NULL);
    assert(position >= 0 && position <= v->loglen);

    if(position == v->loglen){
        VectorAppend(v, elemAddr);
        return;
    }

    if (v->loglen == v->capacity) {
        growData(v);            
    }

    void* dest = (char*)v->data + (size_t)v->elemSize*(size_t)position;
    size_t toBeMovedBytes = (size_t)(v->loglen-position) * (size_t)v->elemSize;
    memmove((char*)dest + v->elemSize, dest, toBeMovedBytes);

    memcpy(dest, elemAddr, v->elemSize);

    v->loglen++;
}

void VectorAppend(vector *v, const void *elemAddr)
{
    assert(v != NULL);
    assert(elemAddr != NULL);

    if(v->loglen == v->capacity){
        growData(v);
    }

    void* slot = (char *)v->data + (size_t)v->loglen * (size_t)v->elemSize; // to be written there
    memcpy(slot, elemAddr, v->elemSize);
    v->loglen++;
}

void VectorDelete(vector *v, int position)
{
    assert(v != NULL);
    assert(position >= 0 && position < v->loglen);

    void* thatPosition = VectorNth(v, position);

    if(v->freeVector != NULL){
        v->freeVector(thatPosition);
    }

    size_t toBeMovedBytes = (size_t)(v->loglen-position-1) * (size_t)v->elemSize;

    memmove(thatPosition, (char*)thatPosition + v->elemSize, toBeMovedBytes);

    v->loglen--;
}

void VectorSort(vector *v, VectorCompareFunction compare)
{
    assert(v != NULL);
    assert(compare != NULL);

    qsort(v->data, v->loglen, v->elemSize, compare);
}

void VectorMap(vector *v, VectorMapFunction mapFn, void *auxData)
{
    assert(v != NULL);
    assert(mapFn != NULL);

    for(int i=0; i<v->loglen; i++){
        void* curr = (char*)v->data + (size_t)i * (size_t)v->elemSize;
        mapFn(curr, auxData);
    }
}

static const int kNotFound = -1;

static int binarySearch(const vector *v, const void *key, VectorCompareFunction searchFn, int startIndex){
    void* startPointer = (char*)v->data + (size_t)startIndex * (size_t)v->elemSize;
    int totalElements = v->loglen - startIndex;

    void* res = bsearch(key, startPointer, totalElements, v->elemSize, searchFn);
    if(res == NULL){
        return kNotFound;
    }

    size_t byteOffset = (size_t)((char*)res - (char*)v->data);
    int index = byteOffset/v->elemSize;
    return index;
}

static int linearSearch(const vector *v, const void *key, VectorCompareFunction searchFn, int startIndex){
    for(int i = startIndex; i < v->loglen; i++){
       void* curr = (char*)v->data + (size_t)i * (size_t)v->elemSize;
       if(searchFn(key, curr) == 0){
        return i;
       }
    }
    return kNotFound;
}

int VectorSearch(const vector *v, const void *key, VectorCompareFunction searchFn, int startIndex, bool isSorted)
{ 
    assert(v != NULL);
    assert(key != NULL);
    assert(startIndex >= 0 && startIndex <= v->loglen);
    assert(searchFn != NULL);

    if(isSorted){
        return binarySearch(v, key, searchFn, startIndex);
    }

    return linearSearch(v, key, searchFn, startIndex);
} 
