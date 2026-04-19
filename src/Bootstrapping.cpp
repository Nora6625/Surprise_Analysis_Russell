#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <random>
#include <algorithm>
#include <cmath>

#include "Split.h"
#include "Bootstrapping.h"
#include "Calculation.h"

using namespace std;

namespace fre
{
   
    //  Random_Select implementation
  

    void Random_Select::SelectFromMap(const map<string, Stock> &sourceMap,
                                      map<string, Stock> &targetMap,
                                      size_t k)
    {
        targetMap.clear();

        if (sourceMap.empty() || k == 0)
            return;

        // Collect iterators to all elements
        vector<map<string, Stock>::const_iterator> itrs;
        itrs.reserve(sourceMap.size());
        for (auto it = sourceMap.cbegin(); it != sourceMap.cend(); ++it)
            itrs.push_back(it);

        // If k > available, just take all
        if (k > itrs.size())
            k = itrs.size();

        // Shuffle iterators
        random_device rd;
        mt19937 gen(rd());
        shuffle(itrs.begin(), itrs.end(), gen);

        // Take first k and copy into targetMap
        for (size_t i = 0; i < k; ++i)
        {
            const auto &it = itrs[i];
            targetMap[it->first] = it->second;
        }
    }

    Random_Select::Random_Select(const map<string, Stock> &BeatFull,
                                 const map<string, Stock> &MeetFull,
                                 const map<string, Stock> &MissFull,
                                 size_t kPerGroup)
        : Beat(BeatFull), Meet(MeetFull), Miss(MissFull)
    {
        // One bootstrap draw: 30 names from each group
        SelectFromMap(this->Beat, selectedBeat, kPerGroup);
        SelectFromMap(this->Meet, selectedMeet, kPerGroup);
        SelectFromMap(this->Miss, selectedMiss, kPerGroup);
    }

    
    //  BootstrapEngine implementation
    

    BootstrapEngine::BootstrapEngine(map<string, Stock> &beatMap,
                                     map<string, Stock> &meetMap,
                                     map<string, Stock> &missMap,
                                     map<string, double> &benchmarkData,
                                     int N_,
                                     int M_,
                                     int numBoot_)
        : BeatFull(beatMap),
          MeetFull(meetMap),
          MissFull(missMap),
          BenchmarkData(benchmarkData),
          N(N_),
          M(M_),
          numBoot(numBoot_)
    {
        if (N < 1)
            N = 1;

        // 2N abnormal-return points: t = -N+1, ..., N
        T = 2 * N;

        // Build benchmark daily returns by date once
        benchRetByDate = Calculation::BuildBenchmarkReturnByDate(BenchmarkData);

        // Allocate and zero all accumulators / result vectors
        sumAARBeat.assign(T, 0.0);
        sumAAR2Beat.assign(T, 0.0);
        sumCAARBeat.assign(T, 0.0);
        sumCAAR2Beat.assign(T, 0.0);

        sumAARMeet.assign(T, 0.0);
        sumAAR2Meet.assign(T, 0.0);
        sumCAARMeet.assign(T, 0.0);
        sumCAAR2Meet.assign(T, 0.0);

        sumAARMiss.assign(T, 0.0);
        sumAAR2Miss.assign(T, 0.0);
        sumCAARMiss.assign(T, 0.0);
        sumCAAR2Miss.assign(T, 0.0);

        meanAARBeat.assign(T, 0.0);
        stdAARBeat.assign(T, 0.0);
        meanCAARBeat.assign(T, 0.0);
        stdCAARBeat.assign(T, 0.0);

        meanAARMeet.assign(T, 0.0);
        stdAARMeet.assign(T, 0.0);
        meanCAARMeet.assign(T, 0.0);
        stdCAARMeet.assign(T, 0.0);

        meanAARMiss.assign(T, 0.0);
        stdAARMiss.assign(T, 0.0);
        meanCAARMiss.assign(T, 0.0);
        stdCAARMiss.assign(T, 0.0);

        summary.assign(3, vector<Vector>(4, Vector(T, 0.0))); // Beat/Meet/Miss × [meanAAR, stdAAR, meanCAAR, stdCAAR]
    }

    void BootstrapEngine::Run()
    {
        if (BeatFull.empty() || MeetFull.empty() || MissFull.empty())
        {
            cerr << "BootstrapEngine: one or more input groups are empty." << endl;
            return;
        }

        int usedBoot = 0; // in case some iterations are skipped

        for (int b = 0; b < numBoot; ++b)
        {
            // (a) Randomly select 30 stocks from each group
            Random_Select sampler(BeatFull, MeetFull, MissFull, static_cast<size_t>(M));

            vector<Stock> beatSample;
            vector<Stock> meetSample;
            vector<Stock> missSample;

            beatSample.reserve(M);
            meetSample.reserve(M);
            missSample.reserve(M);

            for (const auto &kv : sampler.GetBeatSample())
                beatSample.push_back(kv.second);
            for (const auto &kv : sampler.GetMeetSample())
                meetSample.push_back(kv.second);
            for (const auto &kv : sampler.GetMissSample())
                missSample.push_back(kv.second);

            // If any sample is empty, skip this iteration
            if (beatSample.empty() || meetSample.empty() || missSample.empty())
                continue;

            // (c–e) For each stock, compute daily returns and AR versus benchmark
            for (auto &s : beatSample)
                Calculation::ComputeStockAR(s, benchRetByDate);
            for (auto &s : meetSample)
                Calculation::ComputeStockAR(s, benchRetByDate);
            for (auto &s : missSample)
                Calculation::ComputeStockAR(s, benchRetByDate);

            // (f–g) For each group: compute AAR_t and CAAR_T
            Vector AARBeat, CAARBeat;
            Vector AARMeet, CAARMeet;
            Vector AARMiss, CAARMiss;

            Calculation::ComputeGroupCAAR(beatSample, AARBeat, CAARBeat);
            Calculation::ComputeGroupCAAR(meetSample, AARMeet, CAARMeet);
            Calculation::ComputeGroupCAAR(missSample, AARMiss, CAARMiss);

            // If any group did not produce a full 2N window, skip this bootstrap
            if (CAARBeat.size() != static_cast<size_t>(T) ||
                CAARMeet.size() != static_cast<size_t>(T) ||
                CAARMiss.size() != static_cast<size_t>(T))
                continue;

            if (AARBeat.size() != static_cast<size_t>(T) ||
                AARMeet.size() != static_cast<size_t>(T) ||
                AARMiss.size() != static_cast<size_t>(T))
                continue;

            // Accumulate sums for mean / variance
            for (int t = 0; t < T; ++t)
            {
                // Beat
                sumAARBeat[t]  += AARBeat[t];
                sumAAR2Beat[t] += AARBeat[t] * AARBeat[t];
                sumCAARBeat[t]  += CAARBeat[t];
                sumCAAR2Beat[t] += CAARBeat[t] * CAARBeat[t];

                // Meet
                sumAARMeet[t]  += AARMeet[t];
                sumAAR2Meet[t] += AARMeet[t] * AARMeet[t];
                sumCAARMeet[t]  += CAARMeet[t];
                sumCAAR2Meet[t] += CAARMeet[t] * CAARMeet[t];

                // Miss
                sumAARMiss[t]  += AARMiss[t];
                sumAAR2Miss[t] += AARMiss[t] * AARMiss[t];
                sumCAARMiss[t]  += CAARMiss[t];
                sumCAAR2Miss[t] += CAARMiss[t] * CAARMiss[t];
            }

            ++usedBoot;
        }

        if (usedBoot == 0)
        {
            cerr << "BootstrapEngine: no valid bootstrap samples collected." << endl;
            return;
        }

        // Compute mean and standard deviation for AAR / CAAR curves
        for (int t = 0; t < T; ++t)
        {
            // Beat
            meanAARBeat[t]  = sumAARBeat[t]  / usedBoot;
            meanCAARBeat[t] = sumCAARBeat[t] / usedBoot;

            double varAARBeat  = sumAAR2Beat[t]  / usedBoot - meanAARBeat[t]  * meanAARBeat[t];
            double varCAARBeat = sumCAAR2Beat[t] / usedBoot - meanCAARBeat[t] * meanCAARBeat[t];

            stdAARBeat[t]  = (varAARBeat  > 0.0) ? sqrt(varAARBeat)  : 0.0;
            stdCAARBeat[t] = (varCAARBeat > 0.0) ? sqrt(varCAARBeat) : 0.0;

            // Meet
            meanAARMeet[t]  = sumAARMeet[t]  / usedBoot;
            meanCAARMeet[t] = sumCAARMeet[t] / usedBoot;

            double varAARMeet  = sumAAR2Meet[t]  / usedBoot - meanAARMeet[t]  * meanAARMeet[t];
            double varCAARMeet = sumCAAR2Meet[t] / usedBoot - meanCAARMeet[t] * meanCAARMeet[t];

            stdAARMeet[t]  = (varAARMeet  > 0.0) ? sqrt(varAARMeet)  : 0.0;
            stdCAARMeet[t] = (varCAARMeet > 0.0) ? sqrt(varCAARMeet) : 0.0;

            // Miss
            meanAARMiss[t]  = sumAARMiss[t]  / usedBoot;
            meanCAARMiss[t] = sumCAARMiss[t] / usedBoot;

            double varAARMiss  = sumAAR2Miss[t]  / usedBoot - meanAARMiss[t]  * meanAARMiss[t];
            double varCAARMiss = sumCAAR2Miss[t] / usedBoot - meanCAARMiss[t] * meanCAARMiss[t];

            stdAARMiss[t]  = (varAARMiss  > 0.0) ? sqrt(varAARMiss)  : 0.0;
            stdCAARMiss[t] = (varCAARMiss > 0.0) ? sqrt(varCAARMiss) : 0.0;
        }

        // Fill 3×4 summary matrix with full vectors
        // Beat = row 0
        summary[0][0] = meanAARBeat;
        summary[0][1] = stdAARBeat;
        summary[0][2] = meanCAARBeat;
        summary[0][3] = stdCAARBeat;

        // Meet = row 1
        summary[1][0] = meanAARMeet;
        summary[1][1] = stdAARMeet;
        summary[1][2] = meanCAARMeet;
        summary[1][3] = stdCAARMeet;

        // Miss = row 2
        summary[2][0] = meanAARMiss;
        summary[2][1] = stdAARMiss;
        summary[2][2] = meanCAARMiss;
        summary[2][3] = stdCAARMiss;
    }
}
