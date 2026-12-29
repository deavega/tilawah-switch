#include "salat.h"
#include <stdio.h>
#include <math.h>
int main(){ int y,m,d; double la,lo,tz,e; int o[8]; while(scanf("%d-%d-%d %lf %lf %lf %lf",&y,&m,&d,&la,&lo,&tz,&e)==7){ waktu_salat(y,m,d,la,lo,tz,e,o); for(int i=0;i<8;i++)printf("%d ",o[i]); puts(""); } }
