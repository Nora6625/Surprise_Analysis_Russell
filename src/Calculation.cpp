#include "Calculation.h"
#include <algorithm>   
#include <cmath>        

using namespace std;

namespace fre
{
    Vector Calculation::ComputeLogDailyReturn(const Vector& prices)
    {
        size_t n = prices.size();
        Vector ret;

        if (n < 2)
            return ret;

        ret.resize(n - 1);

        for (size_t i = 0; i < n - 1; ++i)
        {
            if (prices[i] <= 0.0 || prices[i + 1] <= 0.0)
                ret[i] = 0.0;     
            else
                ret[i] = log(prices[i + 1] / prices[i]);
        }

        return ret;
    }

    Vector Calculation::ComputeCumulativeReturn(const Vector& logReturn)
    {
        size_t n = logReturn.size();
        Vector cum(n, 0.0);

        double sum = 0.0;
        for (size_t i = 0; i < n; ++i)
        {
            sum += logReturn[i];
            cum[i] = sum;
        }

        return cum;
    }

    map<string, double>
    Calculation::BuildBenchmarkReturnByDate(const map<string, double>& BenchmarkData)
    {
        map<string, double> benchRetByDate;

        if (BenchmarkData.size() < 2)
            return benchRetByDate;

        auto it_prev = BenchmarkData.begin();
        auto it = it_prev;
        ++it;

        for (; it != BenchmarkData.end(); ++it, ++it_prev)
        {
            double p0 = it_prev->second;
            double p1 = it->second;

            double r = 0.0;
            if (p0 > 0.0 && p1 > 0.0)
                r = log(p1 / p0);

            const string& date1 = it->first;
            benchRetByDate[date1] = r;
        }

        return benchRetByDate;
    }


    void Calculation::ComputeStockAR(Stock& s,
                                     const map<string, double>& benchRetByDate)
    {
        Vector prices = s.Getadj_close();
        vector<string> dates = s.GetTradingDays();

        size_t n = prices.size();
        if (n < 2 || dates.size() != n)
        {
            return;
        }

        Vector logRet = ComputeLogDailyReturn(prices);
        size_t m = logRet.size();   
        Vector AR(m);

        for (size_t i = 0; i < m; ++i)
        {
            const string& day = dates[i + 1];

            auto it = benchRetByDate.find(day);
            if (it != benchRetByDate.end())
            {
                double bmRet = it->second;
                AR[i] = logRet[i] - bmRet;  
            }
            else
            {
                AR[i] = 0.0;
            }
        }

        s.setDailyReturn(logRet);

        Vector cumRet = ComputeCumulativeReturn(logRet);
        s.setCumDailyReturn(cumRet);

        s.setAR(AR);
    }


    void Calculation::ComputeGroupCAAR(const vector<Stock>& group,
                                       Vector& AAR,
                                       Vector& CAAR)
    {
        size_t n = group.size();
        if (n == 0)
        {
            AAR.clear();
            CAAR.clear();
            return;
        }

        size_t T = group[0].GetAR().size();
        if (T == 0)
        {
            AAR.clear();
            CAAR.clear();
            return;
        }

        AAR.assign(T, 0.0);
        CAAR.assign(T, 0.0);

        for (const auto& s : group)
        {
            Vector ar = s.GetAR();
            if (ar.size() != T)
                continue;   

            for (size_t t = 0; t < T; ++t)
                AAR[t] += ar[t];
        }

        for (size_t t = 0; t < T; ++t)
            AAR[t] /= static_cast<double>(n);

        double cum = 0.0;
        for (size_t t = 0; t < T; ++t)
        {
            cum += AAR[t];
            CAAR[t] = cum;
        }
    }
}

