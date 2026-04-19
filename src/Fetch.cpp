#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <cstring>
#include <sstream>
#include <fstream>
// multi-threading
#include <thread>
#include <atomic>
#include <chrono>
#include "curl/curl.h"
#include "Split.h"
#include "Fetch.h"
using namespace std;

namespace fre{

    const string api_token_file = "api_token.txt";

    void GetStartAndEndDate(string &startDate, string &endDate, vector<string> TradingDays, string date0, int N)
    {
        auto lower = lower_bound(TradingDays.begin(), TradingDays.end(), date0);
        if (lower == TradingDays.end())
        {
            cout << endl;
            cout << "The announcement date isn't a trading day: " << date0 << endl;
            cout << "No valid closest date found." << endl;
        }
        else
        {
            if (*lower != date0)
            {
                cout << endl;
                cout << "The announcement date isn't a trading day: " << date0 << endl;
                cout << "The closest trading date to " << date0 << " is: " << *lower << endl;
            }

            // If didn't get enough data
            if (distance(TradingDays.begin(), lower) < N)
            {
                cout << endl;
                cout << "No enough data before " << date0 << endl;
            }
            else if (distance(lower, TradingDays.end()) <= N)
            {
                cout << endl;
                cout << "No enough data after " << date0 << endl;
            }
            else
            {
                // Move N days backward
                advance(lower, -N);
                startDate = *lower;
                // Move N days forward
                lower += 2 * N;
                endDate = *lower;
            }
        }
    }

    vector<string> GetDates(map<string, double> BenchmarkData)
    {
        vector<string> Dates;
        for (map<string, double>::iterator itr = BenchmarkData.begin(); itr != BenchmarkData.end(); itr++)
        {
            Dates.push_back(itr->first);
        }
        return Dates;
    }

    Vector GetPrices(map<string, double> BenchmarkData)
    {
        vector<double> prices;
        for (auto itr = BenchmarkData.begin(); itr != BenchmarkData.end(); itr++)
        {
            prices.push_back(itr->second);
        }
        return prices;
    }

    map<string, Stock> VectorToMap(vector<Stock>& StocksVector,string Groupname)
    {
        map<string, Stock> StocksMap;
        for ( Stock& stock: StocksVector)
        {
            stock.setGroup(Groupname);
            StocksMap[stock.GetTicker()]=stock;
        }
        return StocksMap;
    }

    void* myrealloc(void* ptr, size_t size)
    {
        if (ptr)
            return realloc(ptr, size);
        else
            return malloc(size);
    }

    string read_api_token(const string& filename) 
    {
        ifstream fin(filename);
        string token;
        if (fin.is_open()) {
            getline(fin, token);
            fin.close();
        } else {
            throw runtime_error("Failed to open API token file: " + filename);
        }
        return token;
    }
    
    int write_data(void* ptr, size_t size, size_t nmemb, void* data)
    {
        size_t realsize = size * nmemb;
        struct MemoryStruct* mem = (struct MemoryStruct*)data;
        mem->memory = (char*)myrealloc(mem->memory, mem->size + realsize + 1);
        if (mem->memory) {
            memcpy(&(mem->memory[mem->size]), ptr, realsize);
            mem->size += realsize;
            mem->memory[mem->size] = 0;
        }
        return realsize;
    }

     int GetBenchmarkData(map<string,double>& BenchmarkData) // date, AdjPrice
    { 
        string api_token = read_api_token(api_token_file);

        CURL* handle;
        CURLcode status;

        // curl_global_init(CURL_GLOBAL_ALL); 
        handle = curl_easy_init();

        if (!handle) {
            throw runtime_error("Curl init failed!");
        }

        string url_common = "https://eodhistoricaldata.com/api/eod/";
        string start_date = "2025-01-01"; 
        string end_date = "2025-12-31";

        struct MemoryStruct data;
        data.memory = NULL;
        data.size = 0;
        string symbol="IWV";

        string url_request = url_common + symbol + ".US?" + "from=" + start_date + "&to=" + end_date + "&api_token=" + api_token + "&period=d";
        curl_easy_setopt(handle, CURLOPT_URL, url_request.c_str());

        curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:74.0) Gecko/20100101 Firefox/74.0");
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 0);
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 0);

        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);

        status = curl_easy_perform(handle);

        if (status != CURLE_OK) {
            free(data.memory);
            throw runtime_error(string("curl_easy_perform() failed: ") + curl_easy_strerror(status));
        }

        stringstream sData;
        sData.str(data.memory);
        string sAdjClose, sDate;
        double dAdjClose = 0;
        string line;
        
        while (getline(sData, line)) {
            size_t found = line.find('-');
            if (found != std::string::npos){
                sDate = line.substr(0, line.find_first_of(','));
                line.erase(line.find_last_of(','));
                sAdjClose = line.substr(line.find_last_of(',')+1);
                dAdjClose = strtod(sAdjClose.c_str(), NULL); 
                BenchmarkData[sDate]=dAdjClose;
            }
        }
        free(data.memory);
        curl_easy_cleanup(handle);
        // curl_global_cleanup();
        return 0;
    }

    int GetGroupData(vector<Stock> &GroupData, int N, const vector<string>& TradingDays) 
    {
        try {
            // Read API token from file
            string api_token = read_api_token(api_token_file);

            CURL* handle;
            CURLcode status;

            // curl_global_init(CURL_GLOBAL_ALL);
            handle = curl_easy_init();

            if (!handle) {
                throw runtime_error("Curl init failed!");
            }

            string url_common = "https://eodhistoricaldata.com/api/eod/";

            for (auto itr=GroupData.begin(); itr!=GroupData.end();)
            {

                std::this_thread::sleep_for(std::chrono::milliseconds(120)); // sleep

                struct MemoryStruct data;
                data.memory = NULL;
                data.size = 0;
                string date0 = itr->GetDate(); // Get the earning announcment date for the ticker
                string StartDate = "Less", EndDate = "Less";
                GetStartAndEndDate(StartDate, EndDate, TradingDays, date0, N);
                if (StartDate == "Less" || EndDate == "Less")
                {
                    cout << endl;
                    cout << "Warning: " << itr->GetTicker() << " doesn't have enough data" << endl;
                    itr = GroupData.erase(itr);
                    continue;
                }
                else
                {
                    string symbol=itr->GetTicker();
                    string url_request = url_common + itr->GetTicker() + ".US?" + "from=" + StartDate + "&to=" + EndDate + "&api_token=" + api_token + "&period=d";
                    curl_easy_setopt(handle, CURLOPT_URL, url_request.c_str());

                    curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:74.0) Gecko/20100101 Firefox/74.0");
                    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 0);
                    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 0);

                    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data);
                    curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);

                    status = curl_easy_perform(handle);

                    if (status != CURLE_OK) 
                    {
                        if (data.memory) 
                        {
                            free(data.memory);
                            data.memory = NULL;
                        }
                        cerr << "Failed to fetch " << symbol << ": " << curl_easy_strerror(status) << endl;
                        itr = GroupData.erase(itr);
                        continue;
                    }

                    stringstream sData;
                    sData.str(data.memory);
                    string sAdjClose, sDate;
                    double dAdjClose = 0;
                    Vector AdjClose;
                    vector<string> dates;
                    string line;
                    
                    while (getline(sData, line)) 
                    {
                        size_t found = line.find('-');
                        if (found != std::string::npos)
                        {
                            sDate = line.substr(0, line.find_first_of(','));
                            dates.push_back(sDate);
                            line.erase(line.find_last_of(','));
                            sAdjClose = line.substr(line.find_last_of(',')+1);
                            if (sAdjClose.empty())
                            {
                                cout << endl;
                                cout << "Empty adjusted close price for " << symbol << " on date: " << sDate << endl;
                                continue;
                            }
                            dAdjClose = strtod(sAdjClose.c_str(), NULL); 
                            AdjClose.push_back(dAdjClose); 
                        }
                    }
                    // Check if the size equals 2N+1
                    if (AdjClose.size() != static_cast<size_t>(2 * N + 1)) // 对齐数据类型
                    {
                        if (AdjClose.size() == 0)
                        {
                            cout << data.memory << endl;  // 输出原始API响应用于调试
                        }
                        cout << endl;
                        cout << symbol << " does not have enough data. The ticker has been removed." << endl;
                        
                        // Remove this stock from GroupData
                        itr = GroupData.erase(itr); // itr points to next stock
                        continue;  // Continue to fetch next stock
                    }
                    itr->setAdj_close(AdjClose);
                    itr->setDates(dates);
                    free(data.memory);
                    itr++;  // Only increment iterator when processing normally
                }  
            } 
            curl_easy_cleanup(handle);
            // curl_global_cleanup();
        }
        catch (const exception& ex) {
            cerr << "Exception: " << ex.what() << endl;
            return -1;
        }
        catch (...) {
            cerr << "Unknown exception occurred." << endl;
            return -1;
        }

        return 0;
    }

    void ProcessAllGroups(vector<Stock>& beatGroup, vector<Stock>& meetGroup, 
                        vector<Stock>& missGroup, const vector<string>& tradingDays, int N) 
    {
        cout << "Before fetching data from EODHD" << endl;
        cout << "Beat Group: " << beatGroup.size() << " stocks" << endl
             << "Meet Group: " << meetGroup.size() << " stocks" << endl  
             << "Miss Group: " << missGroup.size() << " stocks" << endl;

        // Initialize before fetch data
        curl_global_init(CURL_GLOBAL_DEFAULT);
        
        auto StartTime = chrono::high_resolution_clock::now();
        
        try 
        {
            // Create threads
            thread beatGroupThread(GetGroupData, ref(beatGroup), N, cref(tradingDays));
            thread meetGroupThread(GetGroupData, ref(meetGroup), N, cref(tradingDays)); 
            thread missGroupThread(GetGroupData, ref(missGroup), N, cref(tradingDays));
            
            // Wait for all threads to complete
            beatGroupThread.join();
            meetGroupThread.join();
            missGroupThread.join();
            
            auto EndTime = chrono::high_resolution_clock::now();
            auto running_time = chrono::duration_cast<chrono::seconds>(EndTime - StartTime);
            
            cout << "After fetching data from EODHD" << endl;
            cout << "Beat Group: " << beatGroup.size() << " stocks" << endl
                 << "Meet Group: " << meetGroup.size() << " stocks" << endl  
                 << "Miss Group: " << missGroup.size() << " stocks" << endl;
            cout << "Runtime: " << running_time.count() << " seconds" << endl;
            
            curl_global_cleanup();
        }
        catch (const exception& ex) 
        {
            curl_global_cleanup();
            cerr << "Error in ProcessAllGroups: " << ex.what() << endl;
            throw;
        }
    }
}