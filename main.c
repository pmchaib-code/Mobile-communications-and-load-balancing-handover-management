#include <stdio.h>
#include <stdlib.h>
#include "absM.h"
#include "stations.h"

static void displayStations(t_TOF *F)
{
    int nblk = (int)getHeader(F, "nblk");
    printf("Stations: %ld record(s), %d block(s)\n",
           getHeader(F, "nbrec"), nblk);

    for (int block = 1; block <= nblk; block++)
    {
        type_blockTOF buf;
        readBlock(F, block, &buf);
        printf("  Block %d:", block);
        for (int i = 0; i < buf.nb; i++)
        {
            printf(" %d%s", buf.tab[i].stID, buf.del[i] ? "(deleted)" : "");
        }
        printf("\n");
    }
}

static void testSearch(t_TOF *F, station query)
{
    int block, position, found;
    searchStation(F, query, 1, (int)getHeader(F, "nblk"),
                  &block, &position, &found);
    if (found)
        printf("Search for station %d: found in block %d, position %d\n",
               query.stID, block, position);
    else
        printf("Search for station %d: not found\n", query.stID);
    displayStations(F);
}

int main()
{
    char filename[] = "stations_test.dat";
    t_TOF *F = NULL;
    open(&F, filename, 'N');
    if (F == NULL || F->f == NULL)
    {
        fprintf(stderr, "Could not create %s\n", filename);
        free(F);
        return EXIT_FAILURE;
    }

    bulkLoadingStations(F, 15);
    printf("After bulkLoadingStations:\n");
    displayStations(F);

    station query = {0};
    query.stID = 15;
    printf("After searchStation:\n");
    testSearch(F, query);

    for (int id = 10; id <= 13; id++)
    {
        station added = {0};
        added.stID = id;
        added.position.x = id * 10;
        added.position.y = id * 20;
        added.coverageRadius = 30;
        added.maxcapacity = 80;
        printf("insertStation(%d): %s\n", added.stID,
               insertStation(F, added) ? "inserted" : "already exists");
        printf("After insertStation:\n");
        displayStations(F);
    }

    query.stID = 13;
    printf("After searching for the last inserted station:\n");
    testSearch(F, query);

    close(F);
    if (remove(filename) != 0)
    {
        perror("Could not remove test data file");
        return EXIT_FAILURE;
    }
    return 0;
}