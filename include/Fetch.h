#pragma once
#include <iostream>
#include <string>
#include "Split.h"
using namespace std;

namespace fre{
    struct MemoryStruct
    {
        char* memory;
        size_t size;
    };

    void GetStartAndEndDate(string &startDate, string &endDate, vector<string> TradingDays, string date0, int N);
    vector<string> GetDates(map<string, double> BenchmarkData);
    Vector GetPrices(map<string, double> BenchmarkData);
    // convert GroupData(Miss/Beat/Meet) to Map
    map<string, Stock> VectorToMap(vector<Stock>& StocksVector,string Groupname); 
    
    void* myrealloc(void* ptr, size_t size);
    string read_api_token(const string& filename);
    int write_data(void* ptr, size_t size, size_t nmemb, void* data);

    int GetBenchmarkData(map<string,double>& BenchmarkData);
    int GetGroupData(vector<Stock> &GroupData, int N, const vector<string>& TradingDays);
    void ProcessAllGroups(vector<Stock>& beatGroup, vector<Stock>& meetGroup, 
                     vector<Stock>& missGroup, const vector<string>& tradingDays, int N);
}


