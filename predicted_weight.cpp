#include "header.h"

predicted_weight::predicted_weight(float d, bool adv_or_not, int cng_level,int delay): Distance(d),CongestionLevel(cng_level), HistoricalDelay(delay), adv(adv_or_not)
{
    delay_pattern.push_back(HistoricalDelay);  //storing past record of delay

    if(!adv && d < 0)  // throwing execption for negative edge weight in  normal graph
        throw invalid_argument("Distance cannot be negative");
}
//
float predicted_weight::final_predicted_weight(bool Corridor) const
{
    return final_predicted_weight_impl(Corridor);
}

float predicted_weight::final_predicted_weight_impl(bool Corridor) const
{
 

    float w = 0.5f*Distance + 0.3f*CongestionLevel + 0.2f*HistoricalDelay;

    if(Corridor)
        w -= 5;

    return w;
}
void predicted_weight::update_delay_congestion(int cgs)  // change the congestion and delay 
{
    update_delay_congestion_impl(cgs);   
}

void predicted_weight::update_delay_congestion_impl(int cgs)
{
    CongestionLevel = cgs;
    HistoricalDelay = 2.0f +1.5f * CongestionLevel;  // changing delay bases on congestion level

    if(delay_pattern.size()>10)     // removing the oldest value from array to include latest value
        delay_pattern.erase(delay_pattern.begin());

    delay_pattern.push_back(HistoricalDelay);

    int sum=0;
    for(const auto &x:delay_pattern)
        sum+=x;

    HistoricalDelay=sum/delay_pattern.size();
}


float predicted_weight::get_adjusted_weight(bool corridor,   VehicleType vehicle, Priority priority) const
{
    // if road blocked and vehicle is NOT drone
    if(blocked && vehicle != VehicleType::DRONE)
        return numeric_limits<float>::infinity();

    float w = final_predicted_weight(corridor);

    // vehicle adjustments
    if(vehicle == VehicleType::BIKE)
        w -= 1.0f;

    if(vehicle == VehicleType::TRUCK)
        w += 1.5f;

    if(vehicle == VehicleType::DRONE)
        w *= 0.7f;

    // EXPRESS priority prefers faster routes
    if(priority == Priority::EXPRESS)
        w *= 0.8f;

    return w;
}


