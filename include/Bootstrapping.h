#pragma once

#include<string>
#include<map>
#include<vector>

#include<iostream>

#include "Split.h"

using namespace std;

namespace fre
{
    class Random_Select
    {
        private:

            // Full universe for each group (passed in from Menu.cpp)
            map<string, Stock> Beat;
            map<string, Stock> Meet;
            map<string, Stock> Miss;
            
            // One bootstrap sample (subsets of size <= kPerGroup)
            map<string, Stock> selectedBeat;
            map<string, Stock> selectedMeet;
            map<string, Stock> selectedMiss;

            void SelectFromMap(const map<string, Stock> &sourceMap, map<string, Stock> &targetMap, size_t k);

        public:

            Random_Select(const map<string, Stock> &BeatFull,
                      const map<string, Stock> &MeetFull,
                      const map<string, Stock> &MissFull,
                      size_t kPerGroup = 30);

            const map<string, Stock> &GetBeatSample() const { return selectedBeat; }
            const map<string, Stock> &GetMeetSample() const { return selectedMeet; }
            const map<string, Stock> &GetMissSample() const { return selectedMiss; }

    };




        class BootstrapEngine
    {
    private:
        // References to full groups and benchmark (owned by caller / Menu.cpp)
        map<string, Stock> &BeatFull;
        map<string, Stock> &MeetFull;
        map<string, Stock> &MissFull;
        map<string, double> &BenchmarkData;

        // date -> benchmark daily return (built once from BenchmarkData)
        map<string, double> benchRetByDate;

        int N;        // event window half-width
        int M;        // number of stocks per group per bootstrap (default 30)
        int numBoot;  // number of bootstrap replications (default 40)
        int T;        // number of AR points per stock = 2N

        // Accumulators for mean / variance (Beat)
        Vector sumAARBeat,  sumAAR2Beat;
        Vector sumCAARBeat, sumCAAR2Beat;
        // (Meet)
        Vector sumAARMeet,  sumAAR2Meet;
        Vector sumCAARMeet, sumCAAR2Meet;
        // (Miss)
        Vector sumAARMiss,  sumAAR2Miss;
        Vector sumCAARMiss, sumCAAR2Miss;

        // Final mean / std curves per group
        Vector meanAARBeat,  stdAARBeat;
        Vector meanCAARBeat, stdCAARBeat;

        Vector meanAARMeet,  stdAARMeet;
        Vector meanCAARMeet, stdCAARMeet;

        Vector meanAARMiss,  stdAARMiss;
        Vector meanCAARMiss, stdCAARMiss;

        // 3 × 4 matrix:
        // row: Beat / Meet / Miss
        // col: [Mean AAR, AAR-STD, Mean CAAR, CAAR-STD]
        vector<vector<Vector>> summary;


    public:
        BootstrapEngine(map<string, Stock> &beatMap,
                        map<string, Stock> &meetMap,
                        map<string, Stock> &missMap,
                        map<string, double> &benchmarkData,
                        int N,
                        int M = 30,
                        int numBoot = 40);

        // Run the full bootstrap: select 30 names per group, 40 times, and fill all stats
        void Run();

        // CAAR curves (mean over bootstraps) – for plotting
        const Vector &GetMeanCAARBeat()  const { return meanCAARBeat; }
        const Vector &GetMeanCAARMeet()  const { return meanCAARMeet; }
        const Vector &GetMeanCAARMiss()  const { return meanCAARMiss; }

        // Optional: expose mean AAR curves as well if needed later
        const Vector &GetMeanAARBeat()   const { return meanAARBeat; }
        const Vector &GetMeanAARMeet()   const { return meanAARMeet; }
        const Vector &GetMeanAARMiss()   const { return meanAARMiss; }

        // 3×4 table of [Mean AAR, AAR-STD, Mean CAAR, CAAR-STD]
        const vector<vector<Vector>>& GetSummaryMatrix() const { return summary; }
    };

};
