#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include "Split.h"

using namespace std;

namespace fre
{

    vector<Stock> FileReader::readCSV(const string &Fund, const string &Announcements)
    {

        map<string, vector<Stock>> GroupBySectors;
        vector<Stock> stocks;
        map<string, int> tickerIndex;

        ifstream file(Fund);
        if (!file.is_open())
        {
            cout << "Error: Cannot open file " << Fund << endl;
            return stocks;
        }

        string line;
        getline(file, line); // skip header

        while (getline(file, line))
        {
            if (line.empty() || all_of(line.begin(), line.end(), [](unsigned char c){ return isspace(c); }))
            {
                continue;
            }

            stringstream ss(line);
            Stock stock;
            string ticker, temp, sector;
            getline(ss, ticker, ',');
            getline(ss, temp, ',');
            getline(ss, sector, ',');

            stock.setSectors(ticker, sector);
            stocks.push_back(stock);
            tickerIndex[ticker] = stocks.size() - 1;
        }
        file.close();
        
        ifstream file2(Announcements);
        if (!file2.is_open())
        {
            cout << "Error: Cannot open file " << Fund << endl;
            return stocks;
        }

        string line2;
        getline(file2, line2);

        while (getline(file2, line2))
        {
            if (line2.empty() || all_of(line2.begin(), line2.end(), [](unsigned char c){ return isspace(c); }))
            {
                continue;
            }

            stringstream ss(line2);
            string ticker, date, temp, period_ending;
            double estimate_earning, reported_earning, surprise, surprise_percent;
            getline(ss, ticker, ',');
            getline(ss, date, ',');
            getline(ss, period_ending, ',');

            getline(ss, temp, ',');
            estimate_earning = stod(temp);
            getline(ss, temp, ',');
            reported_earning = stod(temp);
            getline(ss, temp, ',');
            surprise = stod(temp);
            getline(ss, temp, ',');
            surprise_percent = stod(temp);

            auto it = tickerIndex.find(ticker);
            if (it != tickerIndex.end())
            {
                int index = it -> second;
                stocks[index].setData(date, period_ending, estimate_earning, reported_earning, surprise, surprise_percent);
            }
            else
            {
                continue;
            }
        }
        file2.close();
        
        stocks.erase(
            remove_if(stocks.begin(), stocks.end(), [](const Stock &s) 
            { return s.GetSurprisePct() == 0.0 && s.GetReported() == 0.0; }), 
            stocks.end());

        return stocks;

    }

    void Stock::setSectors(const string &ticker_, const string &sector_) {
    ticker = ticker_;
    sector = sector_;
    }

    void Stock::setData(const string &date_,
                        const string &period_ending_,
                        double estimate_earning_,
                        double reported_earning_,
                        double surprise_,
                        double surprise_percent_) {
        date = date_;
        period_ending = period_ending_;
        estimate_earning = estimate_earning_;
        reported_earning = reported_earning_;
        surprise = surprise_;
        surprise_percent = surprise_percent_;
    }

    Split::Split(const vector<Stock>& stocks)
    {
        if (stocks.empty())
        {
            cerr << "Error: No data loaded " << endl;
            return;
        }

        for (const auto &s : stocks)
        {
            GroupBySectors[s.GetSector()].push_back(s);
        }
    }

    void Split::Eliminate()
    {
        for (auto &[sector, stocks] : GroupBySectors)
        {
            if (stocks.size() < 3) // if stocks.size less than 3, directly insert them to MeetGroup
            {
                MeetGroup.insert(MeetGroup.end(), stocks.begin(), stocks.end());
                continue;
            }
            sort(stocks.begin(), stocks.end(), [](const Stock &a, const Stock &b)
            { return a.GetSurprisePct() < b.GetSurprisePct(); });

            size_t n = stocks.size();
            size_t k = max(1, int(n * 0.02));

            stocks.erase(stocks.begin(), stocks.begin() + k);
            stocks.erase(stocks.end() - k, stocks.end());
        }
    }

    void Split::SplitToThreeGroups()
    {
        vector<Stock> tempMiss;
        vector<Stock> tempMeet;
        vector<Stock> tempBeat;

        for (auto &[sector, stocks] : GroupBySectors)
        {
            size_t groupSize = stocks.size() / 3;

            tempMiss = vector<Stock>(stocks.begin(), stocks.begin() + groupSize);
            tempMeet = vector<Stock>(stocks.begin() + groupSize, stocks.begin() + 2 * groupSize);
            tempBeat = vector<Stock>(stocks.begin() + 2 * groupSize, stocks.end());

            MissGroup.insert(MissGroup.end(), tempMiss.begin(), tempMiss.end());
            MeetGroup.insert(MeetGroup.end(), tempMeet.begin(), tempMeet.end());
            BeatGroup.insert(BeatGroup.end(), tempBeat.begin(), tempBeat.end());
        }
    }

    const vector<Stock> &Split::GetBeatGroup() const { return BeatGroup; }
    const vector<Stock> &Split::GetMeetGroup() const { return MeetGroup; }
    const vector<Stock> &Split::GetMissGroup() const { return MissGroup; }
}