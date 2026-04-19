#include <stdio.h>
#include <cmath>
#include "Plot.h"

using namespace fre;

void plotCAAR(Vector& beat, Vector& meet, Vector& miss) {

    if (beat.size() != meet.size() || meet.size() != miss.size()) {
        printf("Three groups don't have same dimension");
        printf("Beat length: '%li'", beat.size());
        printf("Meet length: '%li'", meet.size());
        printf("Miss length: '%li'", miss.size());
        fflush(stdout);
        return;
    }
    // file init, don't change
    FILE *gnuplotPipe,*tempDataFile;
    const char *tempDataFileName = "tempData";

    // 
    double x, y1, y2, y3;
    int i;
    int dataSize = beat.size();
    int N = dataSize/2;
    vector<double> xData(dataSize);

    for(i = 0; i < dataSize; ++i) {
        xData[i] = i-N;
    }

    const char *title = "Avg CAAR";
    const char *xLabel = "Announcement Date";
    const char *yLabel = "Return Percentage";

    gnuplotPipe = popen("gnuplot -persist", "w");
    fprintf(gnuplotPipe, "set grid\n");
    fprintf(gnuplotPipe, "set title '%s'\n", title);
    fprintf(gnuplotPipe, "set arrow from 0,graph(0,0) to 0,graph(1,1) nohead lc rgb 'red'\n");
    fprintf(gnuplotPipe, "set xlabel '%s'\nset ylabel '%s'\n", xLabel, yLabel);
    fflush(stdout);

    
    if (gnuplotPipe) {
        tempDataFile = fopen(tempDataFileName,"w");
        if (tempDataFile == NULL) {
            perror("Error creating temporary file");
            pclose(gnuplotPipe);
            return;
        }
        for (i=0; i < dataSize; i++) {
            x = xData[i];
            y1 = beat[i];
            y2 = meet[i];
            y3 = miss[i];
            fprintf(tempDataFile,"%lf %lf %lf %lf\n",x,y1,y2,y3);
        }
        fclose(tempDataFile);
        
        fprintf(gnuplotPipe, "plot \"%s\" using 1:2 with lines title '%s', \"%s\" using 1:3 with lines title '%s', \"%s\" using 1:4 with lines title '%s'\n", tempDataFileName, "beat", tempDataFileName, "meet", tempDataFileName, "miss");        
        fflush(gnuplotPipe);

        printf("press enter to continue...");
        fflush(stdout); 
        getchar();
        cin.clear();

        // remove(tempDataFileName);
        fprintf(gnuplotPipe,"exit \n");
        pclose(gnuplotPipe);

    } else {        
        printf("gnuplot not found..."); 
        fflush(stdout);
    }
} 


// int main() {
//     int i = 0;
//     int nIntervals = 100;
//     double intervalSize = 10.0;
//     double stepSize = intervalSize/nIntervals;
//     vector<double> xData {0.0};
    
//     Vector beat(101);
//     Vector meet(101);
//     Vector miss(101);
//     double x0 = 0.0;
//     for (i = 0; i < nIntervals; i++) {
//         x0 = xData[i];
//         xData[i+1] = x0 + stepSize;
//     }

//     for (i = 0; i <= nIntervals; i++) {
//         x0 = xData[i];
//         beat[i] = sin(x0)*cos(10*x0);;
//     }
//     for (i = 0; i <= nIntervals; i++) {
//         x0 = xData[i];
//         meet[i] = sin(x0)*cos(5*x0);;
//     }
//     for (i = 0; i <= nIntervals; i++) {
//         x0 = xData[i];
//         miss[i] = sin(x0)*cos(2*x0);;
//     }

//     plotCAAR(beat, meet, miss);
//     return 0;
// }
