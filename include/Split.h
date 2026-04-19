#pragma once

#include <string>
#include <map>
#include <vector>

#include "Matrix.h"

using namespace std;
using namespace fre;

namespace fre
{
    typedef vector<double> Vector;

    class Stock
    {

        private:

            string ticker;
            string sector;
            string date;
            string period_ending;
            double estimate_earning;
            double reported_earning;
            double surprise;
            double surprise_percent;

            Vector adj_close;
            vector<string> dates;
            string group;
            Vector dailyReturn;
            Vector cumDailyReturn;
            Vector AR;

        public:

            Stock() : ticker(""), sector(""), date(""), period_ending(""), 
            estimate_earning(0.0), reported_earning(0.0), surprise(0.0),
            surprise_percent(0.0), adj_close({}), dates({}), group(""), 
            dailyReturn({}), cumDailyReturn({}), AR({}) {}

            Stock(const string &ticker_, const string &sector_, const string &date_, 
                  const string &period_ending_, double estimate_earning_, double reported_earning_,
                  double surprise_, double surprise_percent_, const Vector &adj_close_, 
                  const vector<string> &dates_, string group_, const Vector &dailyReturn_, 
                  const Vector &cumDailyReturn_, const Vector &AR_): 
                  ticker(ticker_), sector(sector_), date(date_), period_ending(period_ending_),
                  estimate_earning(estimate_earning_), reported_earning(reported_earning_), 
                  surprise(surprise_), surprise_percent(surprise_percent_), adj_close(adj_close_), 
                  dates(dates_), group(group_), dailyReturn(dailyReturn_), 
                  cumDailyReturn(cumDailyReturn_), AR(AR_) {}

            string GetTicker() const { return ticker; }
            string GetSector() const { return sector; }
            string GetDate() const { return date; }
            string GetPeriod() const { return period_ending; }
            double GetEstimate() const { return estimate_earning; }
            double GetReported() const { return reported_earning; }
            double GetSurprise() const { return surprise; }
            double GetSurprisePct() const { return surprise_percent; }

            string GetGroup() const { return group; }
            vector<string> GetTradingDays() const { return dates; }
            Vector Getadj_close() const { return adj_close; }
            Vector GetDailyReturn() const { return dailyReturn; }
            Vector GetCumDailyReturn() const { return cumDailyReturn; }
            Vector GetAR() const { return AR; }

            void setSectors(
                const string &ticker_,
                const string &sector_
            );

            void setData(
                const string &date_,
                const string &period_ending_,
                double estimate_earning_,
                double reported_earning_,
                double surprise_,
                double surprise_percent_
            );
            
            void setAdj_close(Vector adj_close_) { adj_close = adj_close_; }
            void setDates(vector<string> dates_) { dates = dates_; }
            void setGroup(string Group) { group = Group; }
            void setDailyReturn(Vector daliyReturn_) { dailyReturn = daliyReturn_; }
            void setCumDailyReturn(Vector cumDailyReturn_) { cumDailyReturn = cumDailyReturn_; }
            void setAR(Vector AR_) { AR = AR_; }

    };

    class FileReader
    {

        public:

            static vector<Stock> readCSV(const string &Fund, const string &Announcements);

    };

    class Split
    {

        private:

            map<string, vector<Stock>> GroupBySectors;

            vector<Stock> BeatGroup;
            vector<Stock> MeetGroup;
            vector<Stock> MissGroup;

        public:

            Split(const vector<Stock>& stocks);
            void Eliminate();
            void SplitToThreeGroups();

            const vector<Stock> &GetBeatGroup() const;
            const vector<Stock> &GetMeetGroup() const;
            const vector<Stock> &GetMissGroup() const;

    };

};