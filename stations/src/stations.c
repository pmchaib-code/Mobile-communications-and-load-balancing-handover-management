#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "absM.h"
#include "stations.h"
#include "lib.h"

void bulkLoadingStations(t_TOF *F, int numberOfStations)
{
    if (numberOfStations <= 0)
        return;

    // TODO :F must be open beffor calling this function
    type_blockTOF buf;
    buf.nb = 0;
    station st;
    int j = 1;
    srand(time(NULL));
    for (int i = 0; i < numberOfStations; i++)
    {
        st.stID = i * 12 + 3;
        st.coverageRadius = rand() % 50 + 10;
        st.maxcapacity = rand() % 100 + 50;
        st.position.x = rand() % 1000;
        st.position.y = rand() % 1000;

        if (buf.nb < MAXTAB * 0.7)
        {
            buf.tab[buf.nb] = st;
            buf.del[buf.nb] = 0;
            buf.nb++;
        }
        else
        {
            writeBlock(F, j, &buf);
            j++;
            buf.tab[0] = st;
            buf.del[0] = 0;
            buf.nb = 1;
        }
    }
    writeBlock(F, j, &buf);
    setHeader(F, "nbrec", numberOfStations);
    setHeader(F, "nblk", j);
    return;
}

void searchStation(t_TOF *F, station s, int lo, int up, int *i, int *j, int *found)
{
    if (up < lo)
    {
        /*
        TODO:
        there is 3 case
        1- less then the smaller
        2- greater thean the greater
        3- in the gap between tow block
        */
        *found = 0;
        *i = lo;
        *j = 0;
        return;
    }

    int mi = lo + (up - lo) / 2;
    type_blockTOF buf;
    readBlock(F, mi, &buf);
    if (s.stID >= buf.tab[0].stID && s.stID <= buf.tab[buf.nb - 1].stID)
    {
        binarysearch(&buf, 0, buf.nb - 1, s.stID, j, found);
        *i = mi;
    }
    else
    {
        if (s.stID < buf.tab[0].stID)
        {
            up = mi - 1;
            searchStation(F, s, lo, up, i, j, found);
        }
        else
        {
            lo = mi + 1;
            searchStation(F, s, lo, up, i, j, found);
        }
    }
}

int insertStation(t_TOF *F, station s)
{
    int i, j, found;
    int up = getHeader(F, "nblk");
    searchStation(F, s, 1, up, &i, &j, &found);
    if (found)
        return 0;

    if (up == 0)
    {
        type_blockTOF buf = {0};
        buf.tab[0] = s;
        buf.nb = 1;
        writeBlock(F, 1, &buf);
        setHeader(F, "nblk", 1);
        setHeader(F, "nbrec", getHeader(F, "nbrec") + 1);
        return 1;
    }

    if (i > up)
    {
        i = up;
        type_blockTOF last;
        readBlock(F, i, &last);
        j = last.nb;
    }

    type_blockTOF buf;
    readBlock(F, i, &buf);

    station items[MAXTAB + 1];
    int count = 0;
    for (int k = 0; k < buf.nb; k++)
    {
        if (!buf.del[k])
            items[count++] = buf.tab[k];
    }

    int insertAt = 0;
    while (insertAt < count && items[insertAt].stID < s.stID)
        insertAt++;
    for (int k = count; k > insertAt; k--)
        items[k] = items[k - 1];
    items[insertAt] = s;
    count++;

    if (count <= MAXTAB)
    {
        buf.nb = count;
        for (int k = 0; k < count; k++)
        {
            buf.tab[k] = items[k];
            buf.del[k] = 0;
        }
        writeBlock(F, i, &buf);
    }
    else
    {
        for (int k = up; k > i; k--)
        {
            type_blockTOF next;
            readBlock(F, k, &next);
            writeBlock(F, k + 1, &next);
        }

        int leftCount = count / 2;
        type_blockTOF left = {0};
        type_blockTOF right = {0};
        left.nb = leftCount;
        right.nb = count - leftCount;

        for (int k = 0; k < left.nb; k++)
        {
            left.tab[k] = items[k];
            left.del[k] = 0;
        }
        for (int k = 0; k < right.nb; k++)
        {
            right.tab[k] = items[leftCount + k];
            right.del[k] = 0;
        }

        writeBlock(F, i, &left);
        writeBlock(F, i + 1, &right);
        setHeader(F, "nblk", up + 1);
    }

    setHeader(F, "nbrec", getHeader(F, "nbrec") + 1);
    return 1;
}

int compactFile(t_TOF *F)
{
    if (F == NULL || F->f == NULL)
        return -1;

    long mblk = getHeader(F, "nblk");
    long nbIns = getHeader(F, "nbrec");
    long nbdel = getHeader(F, "nbdel");
    long total_valid = nbIns - nbdel;
    int b = MAXTAB;

    if (mblk <= 0)
        return 0;

    if (total_valid < 0)
        return -1;

    if ((double)total_valid / ((double)mblk * b) >= 0.5)
        return 0;

    type_blockTOF buf1 = {0};
    type_blockTOF buf2;
    int i = 1, j, k = 1, p = 0;

    while (i <= mblk && total_valid > 0)
    {
        readBlock(F, i, &buf2);
        j = 0;

        while (j < buf2.nb)
        {
            if (buf2.del[j] == 0)
            {
                buf1.tab[p] = buf2.tab[j];
                buf1.del[p] = 0;
                buf1.nb++;
                p++;
                total_valid--;

                if (p >= b * 0.7)
                {
                    writeBlock(F, k, &buf1);
                    k++;
                    p = 0;
                    buf1 = (type_blockTOF){0};
                }
            }

            j++;
        }

        i++;
    }

    if (buf1.nb > 0)
    {
        writeBlock(F, k, &buf1);
        k++;
    }

    setHeader(F, "nblk", k - 1);
    setHeader(F, "nbrec", nbIns - nbdel);
    setHeader(F, "nbdel", 0);

    return 1;
}