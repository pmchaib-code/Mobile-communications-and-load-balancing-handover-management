#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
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

void searchStation(t_TOF *F, int ID, int lo, int up, int *i, int *j, int *found)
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
    if (ID >= buf.tab[0].stID && ID <= buf.tab[buf.nb - 1].stID)
    {
        binarysearch(&buf, 0, buf.nb - 1, ID, j, found);
        *i = mi;
    }
    else
    {
        if (ID < buf.tab[0].stID)
        {
            up = mi - 1;
            searchStation(F, ID, lo, up, i, j, found);
        }
        else
        {
            lo = mi + 1;
            searchStation(F, ID, lo, up, i, j, found);
        }
    }
}

int insertStation(t_TOF *F, station s)
{
    int i, j, found;
    int up = getHeader(F, "nblk");
    searchStation(F, s.stID, 1, up, &i, &j, &found);
    if (found)
        return 0;

    if (up > 0 && i > up)
        i = up;

    int blockIndex = i;
    int deletedRemoved = 0;
    int hasOverflow = 0;
    station carried = s;

    for (;;)
    {
        type_blockTOF buf = {0};
        if (blockIndex <= up)
            readBlock(F, blockIndex, &buf);

        station items[MAXTAB + 1];
        int count = 0;
        int deletedInBlock = 0;
        for (int k = 0; k < buf.nb; k++)
        {
            if (buf.del[k])
                deletedInBlock++;
            else
                items[count++] = buf.tab[k];
        }
        deletedRemoved += deletedInBlock;

        int insertAt = 0;
        while (insertAt < count && items[insertAt].stID < carried.stID)
            insertAt++;
        for (int k = count; k > insertAt; k--)
            items[k] = items[k - 1];
        items[insertAt] = carried;
        count++;

        hasOverflow = count > MAXTAB;
        if (hasOverflow)
        {

            carried = items[MAXTAB];
            count = MAXTAB;
        }

        buf = (type_blockTOF){0};
        buf.nb = count;
        for (int k = 0; k < count; k++)
        {
            buf.tab[k] = items[k];
            buf.del[k] = 0;
        }
        writeBlock(F, blockIndex, &buf);

        if (!hasOverflow)
            break;
        blockIndex++;
    }

    if (blockIndex > up)
        setHeader(F, "nblk", blockIndex);
    setHeader(F, "nbrec", getHeader(F, "nbrec") - deletedRemoved + 1);
    setHeader(F, "nbdel", getHeader(F, "nbdel") - deletedRemoved);
    return 1;
}

int updateStation(t_TOF *F, int ID, char *field, char *value)
{
    /*TODO:  hado 2 probable mistakes ya9adro ysraw
    1-Integer overflow isn’t checked. A very large number can make strtol set errno to ERANGE, but your code still marks it successful. Check errno and ensure the long fits in an int before assigning it. Include <errno.h> and <limits.h>.
    2-Position input still accepts trailing characters. sscanf reads two numbers from "12:34xyz" and returns 2. Check that it consumed the whole string. The char *end in that branch is also unused and can be removed.

    */

    if (F == NULL || F->f == NULL)
        return -1;
    int i, j, found;
    searchStation(F, ID, 1, getHeader(F, "nblk"), &i, &j, &found);
    if (!found)
        return 0;
    type_blockTOF buf;
    readBlock(F, i, &buf);
    int scs = 0;
    if (strcmp(field, "coverageRadius") == 0)
    {
        char *end;
        buf.tab[j].coverageRadius = strtol(value, &end, 10);
        scs = (*end == '\0' && end != value);
    }

    if (strcmp(field, "maxcapacity") == 0)
    {
        char *end;
        buf.tab[j].maxcapacity = strtol(value, &end, 10);
        scs = (*end == '\0' && end != value);
    }

    if (strcmp(field, "position") == 0)
    {
        char *end;
        scs = (sscanf(value, "%d:%d", &buf.tab[j].position.x, &buf.tab[j].position.y) == 2);
    }

    if (scs)
    {
        writeBlock(F, i, &buf);
        return 1;
    }
    return 0;
}

int deletStation(t_TOF *F, int ID)
{
    if (F == NULL || F->f == NULL)
        return -1;
    int i, j, found;
    searchStation(F, ID, 1, getHeader(F, "nblk"), &i, &j, &found);
    if (!found)
        return 0;

    type_blockTOF buf;
    readBlock(F, i, &buf);
    buf.del[j] = 1;
    setHeader(F, "nbdel", getHeader(F, "nbdel") + 1);
    writeBlock(F, i, &buf);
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

    if ((double)total_valid / ((double)mblk * b) >= 0.5 && (double)total_valid / ((double)mblk * b) <= 0.9)
        return 0;

    type_blockTOF buf1 = {0};
    type_blockTOF buf2;
    int i = 1, j, k = 1, p = 0;
    t_TOF staging = {0};
    staging.f = tmpfile();
    if (staging.f == NULL)
        return -1;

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
                    writeBlock(&staging, k, &buf1);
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
        writeBlock(&staging, k, &buf1);
        k++;
    }

    for (int block = 1; block < k; block++)
    {
        type_blockTOF compacted;
        readBlock(&staging, block, &compacted);
        writeBlock(F, block, &compacted);
    }

    fclose(staging.f);
    setHeader(F, "nblk", k - 1);
    setHeader(F, "nbrec", nbIns - nbdel);
    setHeader(F, "nbdel", 0);

    return 1;
}