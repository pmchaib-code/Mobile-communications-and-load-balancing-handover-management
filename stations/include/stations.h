#include <stdio.h>
#include "absM.h"

void bulkLoadingStations(t_TOF *F, int numberOfStations);

void searchStation(t_TOF *F, station s, int lo, int up, int *i, int *j, int *found);

int insertStation(t_TOF *F, station s);

int compactFile(t_TOF *F);