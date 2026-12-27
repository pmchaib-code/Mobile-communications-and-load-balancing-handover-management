#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "absM.h"

void open(t_TOF **F, char *fname, char mode)
{
    *F = malloc(sizeof(t_TOF));
    if (mode == 'E' || mode == 'e')
    {
        (*F)->f = fopen(fname, "rb+");
        if ((*F)->f == NULL)
        {
            perror("can't open file");
            return;
        }
        fread(&((*F)->h), sizeof(t_header), 1, (*F)->f);
    }
    else
    {
        (*F)->f = fopen(fname, "wb+");
        if ((*F)->f == NULL)
        {
            perror("can't create file");
            return;
        }
        (*F)->h.nblk = 0;
        (*F)->h.nbrec = 0;
        (*F)->h.nbdel = 0;
        fwrite(&((*F)->h), sizeof(t_header), 1, (*F)->f);
    }
}

void close(t_TOF *F)
{
    fseek(F->f, 0L, SEEK_SET);
    fwrite(&(F->h), sizeof(t_header), 1, F->f);
    fclose(F->f);
    free(F);
}

void readBlock(t_TOF *F, int i, type_blockTOF *buf)
{
    long ofsset = sizeof(t_header) + (i - 1) * sizeof(type_blockTOF);
    fseek(F->f, ofsset, SEEK_SET);
    fread(buf, sizeof(type_blockTOF), 1, F->f);
}

void writeBlock(t_TOF *F, int i, type_blockTOF *buf)
{
    long ofsset = sizeof(t_header) + (i - 1) * sizeof(type_blockTOF);
    fseek(F->f, ofsset, SEEK_SET);
    fwrite(buf, sizeof(type_blockTOF), 1, F->f);
}

void setHeader(t_TOF *F, char *hname, long val)
{
    if (strcmp(hname, "nblk") == 0)
    {
        F->h.nblk = val;
        return;
    }
    if (strcmp(hname, "nbrec") == 0)
    {
        F->h.nbrec = val;
        return;
    }
    if (strcmp(hname, "nbdel") == 0)
    {
        F->h.nbdel = val;
        return;
    }
    fprintf(stderr, "setHeader : Unknown headerName: \"%s\"\n", hname);
}

long getHeader(t_TOF *F, char *hname)
{
    if (strcmp(hname, "nblk") == 0)
    {
        return F->h.nblk;
    }
    if (strcmp(hname, "nbrec") == 0)
    {
        return F->h.nbrec;
    }
    if (strcmp(hname, "nbdel") == 0)
    {
        return F->h.nbdel;
    }
    fprintf(stderr, "setHeader : Unknown headerName: \"%s\"\n", hname);
}