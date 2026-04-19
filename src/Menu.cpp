#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <cctype>
#include <chrono>

#include "Split.h"
#include "Fetch.h"
#include "Matrix.h"
#include "Bootstrapping.h"
#include "Calculation.h"
#include "Plot.h"

using namespace std;
using namespace fre;

const std::string RESET = "\033[0m";
const std::string BOLD = "\033[1m";
const std::string RED = "\033[31m";
const std::string GREEN = "\033[32m";
const std::string YELLOW = "\033[33m";
const std::string BLUE = "\033[34m";

int main()
{
    const string Fund="iShares-Russell-3000-ETF_fund.csv";
    const string Announcements="Russell3000EarningsAnnouncements.csv";
    FileReader file;
    vector<Stock> stocks=file.readCSV(Fund,Announcements);

    Split StockGroup(stocks);
    StockGroup.Eliminate();
    StockGroup.SplitToThreeGroups();
    vector<Stock> BeatGroup = StockGroup.GetBeatGroup();
    vector<Stock> MeetGroup = StockGroup.GetMeetGroup();
    vector<Stock> MissGroup = StockGroup.GetMissGroup();

    map<string,double> BenchmarkData; // date,AdjClose
    map<string,double> benchRetByDate;  

    map<string, Stock> BeatGroupMap;
    map<string, Stock> MeetGroupMap;
    map<string, Stock> MissGroupMap;

    vector<vector<Vector>> summary;
    Vector BeatCAAR, MeetCAAR, MissCAAR, BeatAAR, MeetAAR, MissAAR;
    
    char option;
    int N;

    while (true)
    {
        cout << "The Menu of 5 Options :" << endl;
        cout << "1. Enter N to retrieve 2N+1 days of historical price data for all stocks." << endl;
        cout << "2. Pull information for one stock." << endl;
        cout << "3. Show expected AAR, AAR-STD, expected CAAR and CAAR-STD for one group." << endl;
        cout << "4. Use gnuplot to display the chart for the expected CAAR of all three groups using X11." << endl;
        cout << "5. Exit the program." << endl << endl;
        cout << "Enter an option: ";
        cin >> option;

        switch (option)
        {
            case '1':
            {
                cout << "Enter a value for N between 30 and 60: ";
                cin >> N;
                cin.clear();

                if (N < 30 || N > 60)
                {
                    cerr << RED << "Invalid Value: N should be between 30 and 60.\n";
                    cout << RESET << endl << endl;
                    break;
                }
                
                auto start_opt1 = std::chrono::high_resolution_clock::now(); // run time test

                GetBenchmarkData(BenchmarkData);
                benchRetByDate = Calculation::BuildBenchmarkReturnByDate(BenchmarkData);

                // get tradingdates to set startdate and enddate for each stock
                vector<string> TradingDays = GetDates(BenchmarkData);
                sort(TradingDays.begin(), TradingDays.end());

                ProcessAllGroups(BeatGroup, MeetGroup, MissGroup, TradingDays, N);

                for (auto& s : BeatGroup)
                    Calculation::ComputeStockAR(s, benchRetByDate);

                for (auto& s : MeetGroup)
                    Calculation::ComputeStockAR(s, benchRetByDate);

                for (auto& s : MissGroup)
                    Calculation::ComputeStockAR(s, benchRetByDate);

                BeatGroupMap = VectorToMap(BeatGroup,"Beat");
                MeetGroupMap = VectorToMap(MeetGroup,"Meet");
                MissGroupMap = VectorToMap(MissGroup,"Miss"); 

                auto end_opt1 = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> elapsed_opt1 = end_opt1 - start_opt1;
                cout << BOLD << "Option 1 execution time: " << elapsed_opt1.count() << " seconds." << RESET << endl; // run time test

                BootstrapEngine b(BeatGroupMap, MeetGroupMap, MissGroupMap, BenchmarkData, N, 30, 40);
                b.Run();
                summary = b.GetSummaryMatrix(); 
                BeatCAAR = b.GetMeanCAARBeat();
                MeetCAAR = b.GetMeanCAARMeet();
                MissCAAR = b.GetMeanCAARMiss();
                BeatAAR = b.GetMeanAARBeat();
                MeetAAR = b.GetMeanAARMeet();
                MissAAR = b.GetMeanAARMiss();
                break;
            }
            
            case '2':
            {
                string ticker = "";
                cout << "Enter ticker here, must be captialized and matches exactly: ";
                cin >> ticker;
                cin.clear();

                Stock s = BeatGroupMap[ticker];

                if (s.GetTicker() == "") s = MeetGroupMap[ticker];

                if (s.GetTicker() == "") s = MissGroupMap[ticker];

                if (s.GetTicker() == "") {
                    cerr << RED << "Invalid Value: ticker " << ticker << " not found!\n" << RESET << endl;
                    break;
                }
                cout << "Ticker is: " << s.GetTicker() << endl;

                /*
                ▪ Daily Prices (Adjusted Closing Prices)
                ▪ Cumulative Daily Returns
                ▪ The group the stock belongs to
                ▪ Earning Announcement Date, Period Ending, Estimated, Reported Earnings, Surprise and Surprise %
                */

                cout << '\n' << BOLD << 
                "Adjusted Closing Prices:   " << YELLOW << s.Getadj_close() << '\n' << RESET << BOLD <<
                "Cumulative Daily Returns:  " << YELLOW << s.GetCumDailyReturn() << '\n' << RESET << BOLD <<
                "Earning Group:             " << YELLOW << s.GetGroup() << '\n' << RESET << BOLD <<
                "Earning Announcement Date: " << YELLOW << s.GetDate() << '\n' << RESET << BOLD <<
                "Period Ending:             " << YELLOW << s.GetPeriod() << '\n' << RESET << BOLD <<
                "Estimated Earning:         " << YELLOW << s.GetEstimate() << '\n' << RESET << BOLD <<
                "Reported Earning:          " << YELLOW << s.GetReported() << '\n' << RESET << BOLD <<
                "Earning Surprise:          " << YELLOW << s.GetSurprise() << '\n' << RESET << BOLD <<
                "Earning Surprise %:        " << YELLOW << s.GetSurprisePct() << RESET << endl;
                break;
            }

            case '3':
            {
                if (summary.empty())
                {
                    cerr << RED << "Please run Option 1 first to perform bootstrapping.\n" 
                        << RESET << endl;
                    break;
                }

                string group = "";
                cout << "Choose from one of the three: beat, meet, or miss: ";
                cin >> group;
                cin.clear();

                transform(group.begin(), group.end(), group.begin(),
                            [](unsigned char c){ return std::tolower(c); });

                int row = -1;
                if (group == "beat")      row = 0;
                else if (group == "meet") row = 1;
                else if (group == "miss") row = 2;
                else
                {
                    cerr << RED << "Invalid Value: must choose from one of the three groups\n"
                        << RESET << endl;
                    break;
                }

                const Vector &expAARVec  = summary[row][0];
                const Vector &stdAARVec  = summary[row][1];
                const Vector &expCAARVec = summary[row][2];
                const Vector &stdCAARVec = summary[row][3];

                cout << BOLD << "Group: " << group << RESET << endl;
                cout << YELLOW << "Expected AAR curve :" << endl;
                cout << expAARVec << RESET;
                cout << YELLOW << "AAR-STD curve      :" << endl;
                cout << stdAARVec << RESET;
                cout << YELLOW << "Expected CAAR curve:" << endl;
                cout << expCAARVec << RESET;
                cout << YELLOW << "CAAR-STD curve     :" << endl;
                cout << stdCAARVec << RESET << endl;
                break;
            }

            case '4':
            {
                cout << endl;
                if (summary.empty())
                {
                    cerr << RED << "Please run Option 1 first to perform bootstrapping before plotting.\n" 
                        << RESET << endl;
                    break;
                }
                try {
                    plotCAAR(BeatCAAR, MeetCAAR, MissCAAR);
                } catch (...) { 
                    cerr << RED << "Errors when plotting: " << endl;
                    cerr << "Try running step 3 if you have not" << RESET << endl;
                    break;
                }
                break;
            }
            case '5':
            {
                cout << "Exiting the program..." << endl;
                return 0;
            }
            default:
                cerr << RED << "Invalid option: enter numerical values between 1 to 5 only. Try again..." << RESET << endl;
                break;
        }
    }
    return 0;
}
