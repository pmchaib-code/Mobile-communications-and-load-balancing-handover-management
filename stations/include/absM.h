#ifndef ABSM_H
#define ABSM_H

#include <stdio.h>
#define MAXTAB 10
typedef struct Position
{
    int x;
    int y;
} Position;

typedef struct station
{
    int stID;
    Position position;
    int coverageRadius;
    int maxcapacity;
} station;

typedef struct type_blockTOF
{
    station tab[MAXTAB];
    int nb;
    int del[MAXTAB];
} type_blockTOF;

typedef struct t_header
{
    long nblk;
    long nbrec;
    long nbdel;
} t_header;

typedef struct t_TOF
{
    FILE *f;
    t_header h;
} t_TOF;

void open(t_TOF **F, char *fname, char mode);
void close(t_TOF *F);
void readBlock(t_TOF *F, int i, type_blockTOF *buf);
void writeBlock(t_TOF *F, int i, type_blockTOF *buf);
void setHeader(t_TOF *F, char *hname, long val);
long getHeader(t_TOF *F, char *hname);
#endif
