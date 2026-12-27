#include <stdio.h>
#include "absM.h"

void binarysearch(type_blockTOF *buf, int lo, int up, int val, int *pos, int *found)
{
    if (lo > up)
    {
        *found = 0;
        *pos = lo;
        return;
    }

    int mid = lo + (up - lo) / 2;

    if (val == buf->tab[mid].stID)
    {

        *found = !buf->del[mid];
        *pos = mid;
    }
    else if (val < buf->tab[mid].stID)
        binarysearch(buf, lo, mid - 1, val, pos, found);
    else
        binarysearch(buf, mid + 1, up, val, pos, found);
}

void therideleted(int *tab, int size, int *i, int *bol)
{
    int j;
    for (j = 0; j < size; j++)
    {
        if (tab[j] == 1)
        {
            *i = j;
            *bol = 1;
            return;
        }
        *bol = 0;
    }
    return;
}