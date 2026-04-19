#pragma once

#include <vector>
#include <map>
#include <cmath>

#include "Split.h"    
#include "Matrix.h"   

using namespace std;

namespace fre
{
    class Calculation
    {
    public:
        static Vector ComputeLogDailyReturn(const Vector& prices);
        static Vector ComputeCumulativeReturn(const Vector& logReturn);

        static map<string, double>
        BuildBenchmarkReturnByDate(const map<string, double>& BenchmarkData);

        static void ComputeStockAR(Stock& s,
                                   const map<string, double>& benchRetByDate);

        static void ComputeGroupCAAR(const vector<Stock>& group,
                                     Vector& AAR,
                                     Vector& CAAR);
    };
}
