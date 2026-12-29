#include <stdio.h>
#include "absM.h"

void bulkLoadingStations(t_TOF *F, int numberOfStations);

void searchStation(t_TOF *F, int id, int lo, int up, int *i, int *j, int *found);

int insertStation(t_TOF *F, station s);

int updateStation(t_TOF *F, int ID, char *field, char *value);

int deletStation(t_TOF *F, int ID);

int compactFile(t_TOF *F);