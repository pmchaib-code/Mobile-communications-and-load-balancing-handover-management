#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "absM.h"
#include "stations.h"

static int readInteger(const char *prompt, int *value)
{
    char line[128];

    for (;;)
    {
        char *end;
        long parsed;

        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL)
            return 0;

        errno = 0;
        parsed = strtol(line, &end, 10);
        while (isspace((unsigned char)*end))
            end++;

        if (end != line && *end == '\0' &&
            errno != ERANGE && parsed >= INT_MIN && parsed <= INT_MAX)
        {
            *value = (int)parsed;
            return 1;
        }

        printf("Please enter a valid integer.\n");
    }
}

static void displayFile(t_TOF *F)
{
    int nblk = (int)getHeader(F, "nblk");

    printf("\nFile: %ld station record(s), %d block(s)\n",
           getHeader(F, "nbrec"), nblk);
    if (nblk == 0)
    {
        printf("The file is empty.\n");
        return;
    }

    for (int block = 1; block <= nblk; block++)
    {
        type_blockTOF buf;
        readBlock(F, block, &buf);
        printf("Block %d:\n", block);
        for (int i = 0; i < buf.nb; i++)
        {
            printf("  ID: %d%s | position: (%d, %d) | radius: %d | capacity: %d\n",
                   buf.tab[i].stID, buf.del[i] ? " (deleted)" : "",
                   buf.tab[i].position.x, buf.tab[i].position.y,
                   buf.tab[i].coverageRadius, buf.tab[i].maxcapacity);
        }
    }
}

static int readStation(station *s)
{
    return readInteger("Station ID: ", &s->stID) &&
           readInteger("Position X: ", &s->position.x) &&
           readInteger("Position Y: ", &s->position.y) &&
           readInteger("Coverage radius: ", &s->coverageRadius) &&
           readInteger("Maximum capacity: ", &s->maxcapacity);
}

static double loadingFactor(t_TOF *F)
{
    long nblk = getHeader(F, "nblk");
    if (nblk <= 0)
        return 0.0;

    long liveStations = getHeader(F, "nbrec") - getHeader(F, "nbdel");
    return (double)liveStations / ((double)nblk * MAXTAB);
}

static void reportLoadingFactor(t_TOF *F, int compactIfNeeded)
{
    long nblk = getHeader(F, "nblk");
    double factor = loadingFactor(F);
    printf("Loading factor: %.2f\n", factor);

    if (!compactIfNeeded || nblk <= 0 ||
        (factor >= 0.5 && factor <= 0.9))
        return;

    int compacted = compactFile(F);
    if (compacted < 0)
    {
        fprintf(stderr, "Automatic compaction failed.\n");
        return;
    }

    if (compacted > 0)
        printf("Compacted. ");
    printf("Loading factor after compaction: %.2f\n", loadingFactor(F));
}

int main(void)
{
    char filename[] = "stations.dat";
    t_TOF *F = NULL;
    int option;

    open(&F, filename, 'N');
    if (F == NULL || F->f == NULL)
    {
        fprintf(stderr, "Could not create %s\n", filename);
        free(F);
        return EXIT_FAILURE;
    }

    do
    {
        printf("\n--- Station menu ---\n"
               "1. Bulk load stations\n"
               "2. Search for a station\n"
               "3. Insert a station\n"
               "4. Delete a station\n"
               "5. Display the file\n"
               "0. Exit\n");

        if (!readInteger("Choose an option: ", &option))
            break;

        switch (option)
        {
        case 1:
        {
            int count;
            if (!readInteger("Number of stations to load: ", &count))
            {
                option = 0;
                break;
            }
            bulkLoadingStations(F, count);
            reportLoadingFactor(F, count > 0);
            displayFile(F);
            break;
        }
        case 2:
        {
            station query = {0};
            int block, position, found;

            if (!readInteger("Station ID to search for: ", &query.stID))
            {
                option = 0;
                break;
            }
            searchStation(F, query.stID, 1, (int)getHeader(F, "nblk"),
                          &block, &position, &found);
            if (found)
                printf("Station found in block %d, position %d.\n",
                       block, position + 1);
            else
                printf("Station not found.\n");
            displayFile(F);
            reportLoadingFactor(F, 0);
            break;
        }
        case 3:
        {
            station added = {0};

            if (!readStation(&added))
            {
                option = 0;
                break;
            }
            int inserted = insertStation(F, added);
            if (inserted > 0)
                printf("Station inserted.\n");
            else if (inserted == 0)
                printf("A station with that ID already exists.\n");
            else
                fprintf(stderr, "Could not insert the station.\n");
            reportLoadingFactor(F, inserted > 0);
            displayFile(F);
            break;
        }
        case 4:
        {
            int id;
            if (!readInteger("Station ID to delete: ", &id))
            {
                option = 0;
                break;
            }

            int deleted = deletStation(F, id);
            if (deleted > 0)
                printf("Station deleted.\n");
            else if (deleted == 0)
                printf("Station not found.\n");
            else
                fprintf(stderr, "Could not delete the station.\n");
            reportLoadingFactor(F, deleted > 0);
            displayFile(F);
            break;
        }
        case 5:
            displayFile(F);
            reportLoadingFactor(F, 0);
            break;
        case 0:
            break;
        default:
            printf("Unknown option. Choose 0 through 5.\n");
            break;
        }
    } while (option != 0);

    close(F);
    return EXIT_SUCCESS;
}
