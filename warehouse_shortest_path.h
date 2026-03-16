template<typename T>
class hyderabad_warehouse
{
    unordered_map<T,vector<pair<T,predicted_weight>>> adj_zones;  //Adjacency List
    unordered_map<string, unordered_map<string,int>> warehouse_inventory;
   mutable atomic<bool>running;
   atomic<bool> isDay;
  thread traffic_thread;
   
   mutable mutex mtx;
  mutable unordered_map<string,int> delivery_count;
mutable vector<vector<T>> route_history;

void auto_update_congestion();   // thread function

public:


int get_item_stock(const string& zone, const string& item) const
{
    lock_guard<mutex> lock(mtx);

    auto zoneIt = warehouse_inventory.find(zone);

    if(zoneIt == warehouse_inventory.end())
        return 0;

    auto itemIt = zoneIt->second.find(item);

    if(itemIt == zoneIt->second.end())
        return 0;

    return itemIt->second;
}



void record_delivery(const vector<T>& path) const;
void show_delivery_statistics() const;
void initialize_inventory();
void show_inventory(const string& zone);
bool reserve_item(const string& zone,const string& item,int qty);


    void set_time(int day); 
    hyderabad_warehouse();

    void connect_zones(const T src_zone, const T dst_zone,  const predicted_weight path_distance);//to build the graph by connecting edges

    const auto& get_warehouse() const;     //to get Adjacency List
    ~hyderabad_warehouse();
    
    
//change the running state of thread 
void change_state(bool state) const
{
running =state;
}


private:
    void connect_zones_impl(const T src_zone,const T dst_zone, const predicted_weight path_distance); //implementation to connect edges

    
};


template<typename T>
void hyderabad_warehouse<T>::initialize_inventory()
{
    vector<string> items =
    {
        "Laptop",
        "Mobile",
        "Shoes",
        "Headphones",
        "Watch",
        "Camera",
        "Tablet",
        "Backpack"
    };

  set<T> allZones;

for(auto& [src, neighbors] : adj_zones)
{
    allZones.insert(src);

    for(auto& [dst, _] : neighbors)
        allZones.insert(dst);
}

for(const auto& zone : allZones)
{
    for(const auto& item : items)
    {
        warehouse_inventory[zone][item] = rand()%200 + 50;
    }
}




}


template<typename T>
void hyderabad_warehouse<T>::show_inventory(const string& zone)
{
    lock_guard<mutex> lock(mtx);

    vector<string> items =
    {
        "Laptop","Mobile","Shoes","Headphones",
        "Watch","Camera","Tablet","Backpack"
    };

    cout<<"\nInventory at "<<zone<<"\n";

    for(size_t i=0;i<items.size();i++)
    {
        cout<<i+1<<". "<<items[i]
            <<" : "<<warehouse_inventory[zone][items[i]]
            <<endl;
    }
}




template<typename T>
void hyderabad_warehouse<T>::record_delivery(const vector<T>& path) const
{
    if(path.size() < 2)
        return;

string route = string(path.front()) + "->" + string(path.back());

    delivery_count[route]++;

    route_history.push_back(path);
}


template<typename T>
void hyderabad_warehouse<T>::show_delivery_statistics() const
{
    cout << CYAN << "\n📊 Delivery Statistics\n" << RESET;

    if(delivery_count.empty())
    {
        cout << YELLOW << "No deliveries recorded yet\n" << RESET;
        return;
    }

    cout << GREEN << "\nRoute Usage Count:\n" << RESET;

    for(const auto& [route,count] : delivery_count)
    {
        cout << route << " -> " << count << " deliveries\n";
    }

    cout << CYAN << "\nRoute History:\n" << RESET;

    int i = 1;

    for(const auto& route : route_history)
    {
        cout << i++ << ". ";

        for(size_t j = 0; j < route.size(); j++)
        {
            cout << route[j];

            if(j != route.size()-1)
                cout << " -> ";
        }

        cout << endl;
    }
}


template<typename T>
bool hyderabad_warehouse<T>::reserve_item(const string& zone,
                                          const string& item,
                                          int qty)
{
    lock_guard<mutex> lock(mtx);

    if(warehouse_inventory[zone][item] >= qty)
    {
        warehouse_inventory[zone][item] -= qty;
        return true;
    }

    return false;
}

template<typename T>
hyderabad_warehouse<T>::hyderabad_warehouse()
{
   // cout<<"hyderabad warehouse has constructed\n\n";
    // cout<<"hyderabad warehouse has constructed\n\n";

    running = true;
    isDay = true;   // default day

    traffic_thread = thread(&hyderabad_warehouse::auto_update_congestion, this);
}

template<typename T>
void hyderabad_warehouse<T>::connect_zones( const T src_zone,const T dst_zone,const predicted_weight path_distance)
{
    connect_zones_impl(src_zone,dst_zone,path_distance);
}

template<typename T>
void hyderabad_warehouse<T>::connect_zones_impl(const T src_zone,const T dst_zone,const predicted_weight path_distance)
{
    adj_zones[src_zone].emplace_back(dst_zone,path_distance);
}



template<typename T>
hyderabad_warehouse<T>::~hyderabad_warehouse()
{
    running = false;

    if(traffic_thread.joinable())
        traffic_thread.join();
}



template<typename T>
void hyderabad_warehouse<T>::set_time(int day)
{
    isDay = day;
}

template<typename T>
const auto& hyderabad_warehouse<T>::get_warehouse() const
{
    return adj_zones;
}

template<typename T>
void hyderabad_warehouse<T>::auto_update_congestion()
{
    random_device rd;
    mt19937 gen(rd());

    while(running)
    {
       int minRange = isDay ? 7 : 0;
        int maxRange = isDay ? 12 : 3;

        uniform_int_distribution<> dist(minRange, maxRange);
        uniform_int_distribution<> blockChance(0,20); 

        {
            lock_guard<mutex> lock(mtx);

            for(auto& [zone, neighbors] : adj_zones)
            {
                for(auto& [dst, weight] : neighbors)
                {
                    // update congestion
                    weight.update_delay_congestion(dist(gen));

                    // simulate road block
                    if(blockChance(gen) ==20)
                        weight.blocked = true;
                    else
                        weight.blocked = false;
                }
            }
        }

        this_thread::sleep_for(chrono::seconds(2));
    }
}



template<typename T>
class path_computation
{
    const hyderabad_warehouse<T>& warehouse;
    VehicleType vehicle;
    Priority priority;

public:
    path_computation(const hyderabad_warehouse<T> &obj,VehicleType v,Priority p);

    void shortest_path(const T &src, const T dest) const;
   void Adv_shortest_path(T src, T dest, bool reroute=false) const;

private:
    void shortest_path_impl(const T &src, const T dest, bool reroute=false) const;
   void Adv_shortest_path_impl(T src, T dest, bool reroute=false) const;

 void print_with_animation(const T& src,const T& dest,   unordered_map<T,T>& parent,  unordered_map<T,float>& dist, bool corridor=false, bool reroute=false) const;
};


template<typename T>
path_computation<T>::path_computation(const hyderabad_warehouse<T>& obj, VehicleType v,Priority p): warehouse(obj), vehicle(v), priority(p)
{
   {
    lock_guard<mutex> lock(coutMutex);
    cout<<"warehouse has taken for path computation\n";
   }
}


template<typename T>
void path_computation<T>::shortest_path(const T &src, const T dest) const
{
    shortest_path_impl(src,dest,false);
}
  

template<typename T>
void path_computation<T>::Adv_shortest_path(T src, T dest, bool reroute) const
{
    Adv_shortest_path_impl(src, dest, reroute);
}

template<typename T>
void path_computation<T>::shortest_path_impl(const T &src, const T dest, bool reroute) const
{
    const auto& stored_zones = warehouse.get_warehouse();

    unordered_map<T,float> dist;
    unordered_map<T,bool> visited;
    unordered_map<T,T> parent;

    set<pair<T,T>> printedBlocked;

    for(const auto& [zone,neighbors] : stored_zones)
    {
        dist[zone] = numeric_limits<float>::infinity();
        visited[zone] = false;

        for(const auto& [neighbor,_] : neighbors)
        {
            dist[neighbor] = numeric_limits<float>::infinity();
            visited[neighbor] = false;
        }
    }

    dist[src] = 0;

    auto cmp = [](const pair<float,T>& a,const pair<float,T>& b)
    {
        return a.first > b.first;
    };

    priority_queue<pair<float,T>, vector<pair<float,T>>, decltype(cmp)> q(cmp);
    q.push({0,src});

    while(!q.empty())
    {
        auto [curDist,node] = q.top();
        q.pop();

        if(visited[node]) continue;
        visited[node] = true;

        if(stored_zones.find(node) == stored_zones.end())
            continue;

        for(const auto& neighbor : stored_zones.at(node))
        {
            if(neighbor.second.blocked &&  vehicle!=VehicleType::DRONE)
            {
                if(!printedBlocked.contains({node,neighbor.first}))
                {
                    cout<<"🚧 Road Blocked: "<<node<<" -> "<<neighbor.first<<endl;
                    printedBlocked.insert({node,neighbor.first});
                }
                continue;
            }

            float weight =
                neighbor.second.get_adjusted_weight(false, vehicle, priority);

            if(dist[neighbor.first] > dist[node] + weight)
            {
                dist[neighbor.first] = dist[node] + weight;
                parent[neighbor.first] = node;
                q.push({dist[neighbor.first], neighbor.first});
            }
        }
    }

    if(dist[dest] == numeric_limits<float>::infinity())
    {
        cout<<"No path found\n";
        return;
    }

    print_with_animation(src,dest,parent,dist,false,reroute);
}

template<typename T>
void path_computation<T>::Adv_shortest_path_impl(T src, T dest, bool reroute) const
{
    const auto& stored_zones = warehouse.get_warehouse();

    unordered_map<T,float> dist;
    unordered_map<T,T> parent;

    set<pair<T,T>> printedBlocked;

    for(const auto& [zone, neighbors] : stored_zones)
    {
        dist[zone] = numeric_limits<float>::infinity();

        for(const auto& [neighbor, _] : neighbors)
        {
            dist[neighbor] = numeric_limits<float>::infinity();
        }
    }

    dist[src] = 0;

    int V = dist.size();

    for(int i = 0; i < V - 1; i++)
    {
        for(const auto& [u, neighbors] : stored_zones)
        {
            for(const auto& [v, weightObj] : neighbors)
            {
                if(weightObj.blocked && vehicle!=VehicleType::DRONE)
                {
                    if(!printedBlocked.contains({u,v}))
                    {
                        cout<<"🚧 Road Blocked: "<<u<<" -> "<<v<<endl;
                        printedBlocked.insert({u,v});
                    }
                    continue;
                }

                float w = weightObj.get_adjusted_weight(true, vehicle, priority);

                if(dist[u] != numeric_limits<float>::infinity() &&
                   dist[v] > dist[u] + w)
                {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                }
            }
        }
    }

    for(const auto& [u, neighbors] : stored_zones)
    {
        for(const auto& [v, weightObj] : neighbors)
        {
            if(weightObj.blocked)
                continue;

            float w = weightObj.get_adjusted_weight(true, vehicle, priority);

            if(dist[u] != numeric_limits<float>::infinity() &&
               dist[v] > dist[u] + w)
            {
                throw runtime_error("Negative cycle detected in warehouse route network");
            }
        }
    }

    if(dist[dest] == numeric_limits<float>::infinity())
    {
        cout << "No path found\n";
        return;
    }

   print_with_animation(src, dest, parent, dist, true, reroute);
}

template<typename T>
void path_computation<T>::print_with_animation(const T& src,
                                               const T& dest,
                                               unordered_map<T,T>& parent,
                                               unordered_map<T,float>& dist,
                                               bool corridor,
                                               bool reroute) const
{
    static atomic<bool> pathPrinted(false);

    // Reset flag for new delivery
    if(!reroute)
        pathPrinted = false;

    vector<T> path;
    T curr = dest;

    while(curr != src && parent.find(curr) != parent.end())
    {
        path.push_back(curr);
        curr = parent[curr];
    }

    path.push_back(src);
    reverse(path.begin(), path.end());

    // If another thread already printed route, just record delivery
    if(!reroute && pathPrinted.exchange(true))
{
    vector<T> tempPath = {src, dest};
    warehouse.record_delivery(tempPath);
    return;
}

    static int rerouteCount = 0;

    if(!reroute)
        rerouteCount = 0;

    const auto& graph = warehouse.get_warehouse();
    
    
 {
    lock_guard<mutex> lock(coutMutex);
    cout << GREEN << "\nDispatching delivery vehicle...\n" << RESET;
   
}

    for(int i = 0; i < 30; i++)
    {
        cout << "\r";
        for(int j = 0; j < i; j++)
            cout << " ";
        cout << "🚚 Delivering...";
        cout.flush();
        this_thread::sleep_for(chrono::milliseconds(80));
    }
    cout << endl;

    cout << "\nPath from " << CYAN << src << RESET
         << " 🏭 to " << CYAN << dest << RESET << " 🏭 :\n\n";

    for(size_t i = 0; i < path.size(); i++)
    {
        cout << CYAN << path[i] << RESET;
        cout.flush();

        this_thread::sleep_for(chrono::milliseconds(600));

        cout << "\n📍 Reached: " << path[i] << endl;

        // ---------- SMART TRAFFIC REROUTE ----------
       if(i != path.size()-1 && rerouteCount < 1)
        {
            const auto& neighbors = graph.at(path[i]);

            for(const auto& neighbor : neighbors)
            {
                if(neighbor.first == path[i+1])
                {
                    float newWeight = neighbor.second.get_adjusted_weight(false,   vehicle,priority);

                    float previousWeight = dist[path[i+1]] - dist[path[i]];

                    if(newWeight > previousWeight * 1.1)
                    {
                        rerouteCount++;

                        cout << "⚠ Heavy Traffic Detected: "
                             << path[i] << " -> " << path[i+1] << endl;

                        cout << "⚠ Traffic increased. Recomputing route...\n";
                        cout << "🔄 Re-routing from " << path[i] << "...\n";

                        // choose rerouting algorithm based on route type
                       if(corridor)
                  {
                      Adv_shortest_path_impl(path[i], dest,true);
                  }
                    else
                   {
                   shortest_path_impl(path[i], dest, true);
                      }
                     return;
                    }
                }
            }
        }

        if(i != path.size()-1)
        {
            cout << MAGENTA << " --> " << RESET;
            cout.flush();
            this_thread::sleep_for(chrono::milliseconds(400));
        }
    }

    float BASELINE = corridor ? 10.0f : 20.0f;
    float cost = dist[dest] + BASELINE;

    cout << "\n\n" << GREEN << "Predicted Travel Cost: "
         << cost << RESET << endl;

    float avgSpeed;

    if(vehicle == VehicleType::BIKE)
        avgSpeed = 55.0f;
    else if(vehicle == VehicleType::TRUCK)
        avgSpeed = 40.0f;
    else
        avgSpeed = 75.0f;

    float estimatedTime = (cost / avgSpeed) * 60;

    int hours = estimatedTime / 60;
    int minutes = (int)estimatedTime % 60;

    cout << BLUE << "⏱ Estimated Delivery Time: "
         << hours << " hr " << minutes << " min"
         << RESET << endl;

    warehouse.record_delivery(path);
}




