#ifndef HEADER_H
#define HEADER_H

#include<iostream>
#include<string>
#include<memory>
#include<vector>
#include<unordered_map>
#include<limits>
#include<algorithm>
#include<queue>
#include<cstdlib>
#include<ctime>
#include<stack>
#include<ranges>
#include<thread>
#include<chrono>
#include <atomic>
#include <mutex>
#include<random>
#include<set>
#include <algorithm>
#include <fstream>
#include <cstdlib>

using namespace std;

extern mutex coutMutex;


// -------- ENUMS --------
enum class VehicleType
{
    BIKE,
    TRUCK,
    DRONE
};

enum class Priority
{
    NORMAL,
    EXPRESS
};


// -------- VEHICLE SYSTEM --------
struct DeliveryVehicle
{
    string id;
    VehicleType type;
    float speed;
    float capacity;
    string location;
};


// -------- DELIVERY ASSIGNMENT --------
struct DeliveryAssignment
{
    unique_ptr<DeliveryVehicle> vehicle;
    float load;
};


// -------- ORDER SYSTEM --------
struct Order
{
    int orderID;
    string source;
    string destination;

    vector<string> items;
    vector<int> quantities;
    vector<float> weights;

    float totalWeight = 0;

    Priority priority;

    int routeType;   
};



#define CYAN    "\033[1;36m"
#define MAGENTA "\033[1;35m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define RED     "\033[1;31m"
#define BLUE    "\033[1;34m"
#define RESET   "\033[0m"


// NON-TEMPLATE CLASS DECLARATION


struct predicted_weight         //to get total cost by considering real world parmeters
{
    float Distance;
    int CongestionLevel;
    int HistoricalDelay;
    bool adv;
    vector<int>delay_pattern;
    bool blocked = false;

    predicted_weight(float d,bool adv_or_not=false,int cng_level=1,int delay=1);  //constructor

    float final_predicted_weight(bool) const;   //to provide the final total cost by considering all parameters
    void update_delay_congestion(int cgs);      // update congestion level to justify the real time change of traffic
 
  
  float get_adjusted_weight(bool corridor,  VehicleType vehicle, Priority priority)  const;

private:
    float final_predicted_weight_impl(bool) const;
    void update_delay_congestion_impl(int cgs);
  
};




#endif
