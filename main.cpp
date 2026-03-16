#include "header.h"
#include "warehouse_shortest_path.h"

mutex coutMutex;

int generate_order_id()
{
    static int currentID = 1000;   // starting order ID
    return currentID++;
}

vector<Order> orders;


atomic<bool> firstVehicleDone(false);


template<typename T>
void show_graph(const hyderabad_warehouse<T>& warehouse)
{
    export_graphviz(warehouse);

    cout << "Generating graph...\n";

    system("dot -Tpng warehouse_graph.dot -o warehouse_graph.png");

    cout << "Opening graph viewer...\n";

    system("xdg-open warehouse_graph.png &");
}


#include <fstream>

template<typename T>
void export_graphviz(const hyderabad_warehouse<T>& warehouse)
{
    std::ofstream file("warehouse_graph.dot");

    file << "digraph Warehouse {\n";

    // Layout settings
    file << "rankdir=LR;\n";
    file << "ratio=compress;\n";
    file << "nodesep=0.4;\n";
    file << "ranksep=0.6;\n";
    file << "overlap=false;\n";
    file << "splines=true;\n";

    // Node style
    file << "node [shape=ellipse fontsize=11 width=1.1 height=0.5 fontname=\"Arial\"];\n";

    // Edge style
    file << "edge [fontsize=10 fontname=\"Arial\"];\n";

    const auto& graph = warehouse.get_warehouse();

    for(const auto& [src, neighbors] : graph)
    {
        for(const auto& [dst, weight] : neighbors)
        {
            file << "\"" << src << "\" -> \"" << dst
                 << "\" [label=\"" << weight.Distance << " km\"];\n";
        }
    }

    file << "}\n";

    file.close();
}

int main()
{
    srand(time(0));

    string locations[] =
    {
        "Madhapur","Gachibowli","HITEC City","Kukatpally",
        "Secunderabad","Begumpet","Ameerpet","Banjara Hills","Jubilee Hills"
    };

    unique_ptr<hyderabad_warehouse<string>> amazon =
        make_unique<hyderabad_warehouse<string>>();

    unique_ptr<hyderabad_warehouse<string>> flipkart = nullptr;

    unique_ptr<hyderabad_warehouse<string>> myntra =
        make_unique<hyderabad_warehouse<string>>();

    unique_ptr<hyderabad_warehouse<string>> ajio = nullptr;

    vector<DeliveryVehicle> fleet =
    {
        {"V1",VehicleType::BIKE,55,15,""},
        {"V2",VehicleType::TRUCK,40,500,""},
        {"V3",VehicleType::DRONE,75,5,""}
    };

    // -------- NORMAL warehouse --------
    amazon->connect_zones("Madhapur","Gachibowli",{5,false});
    amazon->connect_zones("Gachibowli","HITEC City",{4,false});
    amazon->connect_zones("HITEC City","Kukatpally",{6,false});
    amazon->connect_zones("Kukatpally","Secunderabad",{7,false});
    amazon->connect_zones("Secunderabad","Begumpet",{3,false});
    amazon->connect_zones("Begumpet","Ameerpet",{2,false});
    amazon->connect_zones("Ameerpet","Banjara Hills",{4,false});
    amazon->connect_zones("Banjara Hills","Jubilee Hills",{3,false});
    amazon->connect_zones("Jubilee Hills","Begumpet",{8,false});
    amazon->connect_zones("Madhapur","HITEC City",{3,false});
    amazon->connect_zones("HITEC City","Begumpet",{5,false});
    amazon->connect_zones("Gachibowli","Kukatpally",{5,false});
    amazon->connect_zones("Ameerpet","Madhapur",{8,false});

    // -------- corridor warehouse --------
    myntra->connect_zones("Madhapur","Gachibowli",{10,true});
    myntra->connect_zones("Gachibowli","HITEC City",{4,true});
    myntra->connect_zones("HITEC City","Kukatpally",{6,true});
    myntra->connect_zones("Kukatpally","Secunderabad",{8,true});
    myntra->connect_zones("Secunderabad","Begumpet",{3,true});
    myntra->connect_zones("Begumpet","Ameerpet",{2,true});
    myntra->connect_zones("Ameerpet","Banjara Hills",{1,true});
    myntra->connect_zones("Banjara Hills","Jubilee Hills",{3,true});
    myntra->connect_zones("HITEC City","Banjara Hills",{7,true});
    myntra->connect_zones("Gachibowli","Secunderabad",{10,true});

    amazon->initialize_inventory();
    myntra->initialize_inventory();

    cout << CYAN
         << "\n__________________________________________________\n";
    cout << "  WAREHOUSE ROUTING - HYDERABAD\n";
    cout << "__________________________________________________\n"
         << RESET;

    int choice;

    while(true)
    {
        cout << MAGENTA << "\n----------- MAIN MENU -----------\n" << RESET;

        cout << YELLOW
             << "1. Test Shortest Route (Normal)\n"
             << "2. Transfer Ownership (Amazon <-> Flipkart)\n"
             << "3. Show Current Owner (Normal)\n"
             << "4. Test Corridor Route\n"
             << "5. Transfer Corridor Ownership (Myntra <-> Ajio)\n"
             << "6. Show Corridor Owner\n"
             << "7. Show Delivery Statistics\n"
             << "8. Create Order\n"
             << "9. Show Inventory\n"
             << "10. Deliver Order\n"
             << "11. display the warehouse layout(graph)\n"
             << "0. Exit\n"
             << RESET;

        cout << CYAN << "Enter choice: " << RESET;
        cin >> choice;

        if(choice == 0)
        {
            cout << GREEN << "\nSystem shutting down safely...\n" << RESET;
            break;
        }

        switch(choice)
        {

        case 1:
        case 4:
        {
            cout << BLUE << "\nAvailable Locations:\n" << RESET;

            for(int i=0;i<9;i++)
                cout << GREEN << i+1 << ". " << locations[i] << RESET << endl;

            int src,dst,day;

            cout << CYAN << "\nEnter source number: ";
            cin >> src;

            cout << CYAN << "Enter destination number: ";
            cin >> dst;

            if(src==dst)
            {
                cout<<RED<<"Enter different source and destination\n"<<RESET;
                break;
            }

            cout << CYAN << "Day(1) or Night(0): ";
            cin >> day;

            int p;
            cout << CYAN
                 << "Delivery Priority (1.Normal 2.Express): ";
            cin >> p;

            Priority priority = static_cast<Priority>(p-1);

            hyderabad_warehouse<string>* current=nullptr;

            if(choice==1)
                current = (amazon) ? amazon.get() : flipkart.get();
            else
                current = (myntra) ? myntra.get() : ajio.get();

            path_computation<string> path(*current,
                                          VehicleType::BIKE,
                                          priority);

            current->set_time(day);

            cout << GREEN << "\nComputing Optimal Route...\n" << RESET;

            if(choice==1)
                path.shortest_path(locations[src-1],locations[dst-1]);
            else
                path.Adv_shortest_path(locations[src-1],locations[dst-1]);

            break;
        }

        case 2:
        {
            cout << YELLOW << "\nTransferring Regular Warehouse Ownership...\n";

            if(amazon)
            {
                flipkart = move(amazon);
                cout << GREEN << "Amazon -> Flipkart\n";
            }
            else if(flipkart)
            {
                amazon = move(flipkart);
                cout << GREEN << "Flipkart -> Amazon\n";
            }
            else
                cout << RED << "No owner to transfer!\n";

            break;
        }

        case 3:
        {
            cout << CYAN << "\nCurrent Regular Warehouse Owner: ";

            if(amazon)
                cout << GREEN << "Amazon\n";
            else if(flipkart)
                cout << GREEN << "Flipkart\n";
            else
                cout << RED << "None\n";

            cout << endl;
            break;
        }

        case 5:
        {
            cout << YELLOW << "\nTransferring Corridor Ownership...\n";

            if(myntra)
            {
                ajio = move(myntra);
                cout << GREEN << "Myntra -> Ajio\n";
            }
            else if(ajio)
            {
                myntra = move(ajio);
                cout << GREEN << "Ajio -> Myntra\n";
            }
            else
                cout << RED << "No corridor owner!\n";

            break;
        }

        case 6:
        {
            cout << CYAN << "\nCurrent Corridor Owner: ";

            if(myntra)
                cout << GREEN << "Myntra\n";
            else if(ajio)
                cout << GREEN << "Ajio\n";
            else
                cout << RED << "None\n";

            cout << endl;
            break;
        }

        case 7:
        {
            cout << CYAN << "\nSelect Warehouse Statistics\n";
            cout << "1. Amazon / Flipkart\n";
            cout << "2. Myntra / Ajio\n";

            int opt;
            cin >> opt;

            if(opt == 1)
            {
                if(amazon)
                    amazon->show_delivery_statistics();
                else if(flipkart)
                    flipkart->show_delivery_statistics();
            }
            else if(opt == 2)
            {
                if(myntra)
                    myntra->show_delivery_statistics();
                else if(ajio)
                    ajio->show_delivery_statistics();
            }

            break;
        }
case 8:
{
    Order o;

    o.orderID = generate_order_id();
    cout<<CYAN<<"Generated Order ID: "<<o.orderID<<RESET<<endl;

    cout<<MAGENTA<<"\n----------- SELECT SOURCE LOCATION -----------\n"<<RESET;

    for(int i=0;i<9;i++)
        cout<<GREEN<<i+1<<". "<<locations[i]<<RESET<<endl;

    int src,dst;

    cout<<CYAN<<"\nChoose source location: "<<RESET;
    cin>>src;

    if(src < 1 || src > 9)
    {
        cout<<RED<<"Invalid source location\n"<<RESET;
        break;
    }

    o.source = locations[src-1];

 int routeType;

cout<<CYAN<<"\nSelect Warehouse Network:\n"<<RESET;
cout<<"1. Normal (Amazon / Flipkart)\n";
cout<<"2. Corridor (Myntra / Ajio)\n";

cin>>routeType;

o.routeType = routeType;  

hyderabad_warehouse<string>* current = nullptr;

if(routeType == 1)
{
    current = (amazon) ? amazon.get() : flipkart.get();
}
else if(routeType == 2)
{
    current = (myntra) ? myntra.get() : ajio.get();
}
else
{
    cout<<RED<<"Invalid network\n"<<RESET;
    break;
}

if(!current)
{
    cout<<RED<<"No warehouse owner available\n"<<RESET;
    break;
}
    cout<<CYAN<<"\nInventory available in "<<o.source<<":\n"<<RESET;
    current->show_inventory(o.source);

    cout<<MAGENTA<<"\n----------- ITEM SELECTION -----------\n"<<RESET;

    unordered_map<string,float> itemWeights =
    {
        {"Laptop",2.5},
        {"Mobile",0.4},
        {"Shoes",1.2},
        {"Headphones",0.3},
        {"Watch",0.2},
        {"Camera",1.5},
        {"Tablet",0.8},
        {"Backpack",0.7}
    };

    vector<string> itemNames =
    {
        "Laptop","Mobile","Shoes","Headphones",
        "Watch","Camera","Tablet","Backpack"
    };

    cout<<CYAN<<"\nAvailable Items:\n"<<RESET;

    for(size_t i=0;i<itemNames.size();i++)
    {
        cout<<BLUE<<i+1<<". "<<itemNames[i]
            <<" | Weight: "<<itemWeights[itemNames[i]]
            <<" kg"<<RESET<<endl;
    }

    int n;
    cout<<CYAN<<"\nNumber of different product types: "<<RESET;
    cin>>n;

    if(n <= 0 || n > (int)itemNames.size())
    {
        cout<<RED<<"Invalid number of item types\n"<<RESET;
        break;
    }

    set<string> selectedItems;

    for(int i=0;i<n;i++)
    {
        int itemChoice, qty;

        cout<<CYAN<<"\nItem "<<i+1<<":"<<RESET<<endl;

        cout<<BLUE<<"Select product (1-"<<itemNames.size()<<"): "<<RESET;
        cin>>itemChoice;

        if(itemChoice < 1 || itemChoice > (int)itemNames.size())
        {
            cout<<RED<<"Invalid product selection\n"<<RESET;
            i--;
            continue;
        }

        string item = itemNames[itemChoice-1];

        if(selectedItems.count(item))
        {
            cout<<RED<<"Item already selected\n"<<RESET;
            i--;
            continue;
        }

        float weight = itemWeights[item];

        int stock = current->get_item_stock(o.source,item);

        if(stock == 0)
        {
            cout<<RED<<"Item out of stock\n"<<RESET;
            i--;
            continue;
        }

        cout<<CYAN<<"Enter quantity for "<<item
            <<" (Max "<<stock<<"): "<<RESET;
        cin>>qty;

        if(qty <= 0 || qty > stock)
        {
            cout<<RED<<"Invalid quantity. Available: "
                <<stock<<RESET<<endl;
            i--;
            continue;
        }

        // reserve stock
        if(!current->reserve_item(o.source,item,qty))
        {
            cout<<RED<<"Stock reservation failed\n"<<RESET;
            i--;
            continue;
        }

        // insert AFTER validation
        selectedItems.insert(item);

        o.items.push_back(item);
        o.quantities.push_back(qty);
        o.weights.push_back(weight);

        o.totalWeight += weight * qty;

        cout<<GREEN<<"Added "<<qty<<" x "<<item
            <<" ("<<weight*qty<<" kg)\n"<<RESET;
    }

    cout<<MAGENTA<<"\n----------- DESTINATION -----------\n"<<RESET;

    for(int i=0;i<9;i++)
        cout<<GREEN<<i+1<<". "<<locations[i]<<RESET<<endl;

    cout<<CYAN<<"\nChoose destination location: "<<RESET;
    cin>>dst;

    if(dst < 1 || dst > 9)
    {
        cout<<RED<<"Invalid destination\n"<<RESET;
        break;
    }

    if(src == dst)
    {
        cout<<RED<<"Source and destination cannot be the same\n"<<RESET;
        break;
    }

    o.destination = locations[dst-1];

    cout<<MAGENTA<<"\n----------- DELIVERY PRIORITY -----------\n"<<RESET;

    int p;
    cout<<CYAN<<"Priority (1 Normal 2 Express): "<<RESET;
    cin>>p;

    if(p != 1 && p != 2)
    {
        cout<<RED<<"Invalid priority\n"<<RESET;
        break;
    }

    o.priority = static_cast<Priority>(p-1);

    orders.push_back(o);

    cout<<GREEN<<"\nOrder created successfully\n"<<RESET;

    break;
}
case 9:
{
    string zone;

    cout << "\nWarehouse Locations:\n";
    for(int i=0;i<9;i++)
    {
        cout << i+1 << ". " << locations[i] << endl;
    }

    int locChoice;

    cout << "Choose location: ";
    cin >> locChoice;

    if(locChoice < 1 || locChoice > 9)
    {
        cout << "Invalid location\n";
        break;
    }

    zone = locations[locChoice-1];

    int routeType;

    cout << "\nSelect Warehouse Network:\n";
    cout << "1. Normal (Amazon / Flipkart)\n";
    cout << "2. Corridor (Myntra / Ajio)\n";

    cin >> routeType;

    hyderabad_warehouse<string>* current = nullptr;

    if(routeType == 1)
        current = (amazon) ? amazon.get() : flipkart.get();
    else if(routeType == 2)
        current = (myntra) ? myntra.get() : ajio.get();
    else
    {
        cout << "Invalid network selection\n";
        break;
    }

    if(!current)
    {
        cout << "No warehouse owner available\n";
        break;
    }

    current->show_inventory(zone);

    break;
}

case 10:
{
    if(orders.empty())
    {
        cout<<"No orders available\n";
        break;
    }

    cout<<"\nAvailable Orders:\n";

    for(const auto &o : orders)
    {
        cout<<YELLOW<<"Order ID: "<<o.orderID
            <<" | "<<o.source<<" -> "<<o.destination
            <<" | Weight: "<<o.totalWeight<<" kg"<<RESET<<"\n";
    }

    int id;
    cout<<CYAN<<"\nEnter Order ID to deliver: "<<RESET;
    cin>>id;

    Order *o=nullptr;

    for(auto &ord:orders)
    {
        if(ord.orderID==id)
        {
            o=&ord;
            break;
        }
    }

    if(o==nullptr)
    {
        cout<<"Order not found\n";
        break;
    }

    cout<<BLUE<<"\nDelivering Order ID: "<<o->orderID<<RESET<<endl;
    cout<<"Source: "<<o->source<<endl;
    cout<<"Destination: "<<o->destination<<endl;
    cout<<"Total Weight: "<<o->totalWeight<<" kg\n";

    cout<<YELLOW<<"\nItems in this order:\n"<<RESET;

    for(size_t i=0;i<o->items.size();i++)
    {
        cout<<GREEN<<o->items[i]<<" x"<<o->quantities[i]<<RESET<<endl;
    }

    if(o->priority==Priority::EXPRESS)
        cout<<"Priority: EXPRESS\n";
    else
        cout<<"Priority: NORMAL\n";

    float remainingWeight=o->totalWeight;

    vector<DeliveryAssignment> vehiclesUsed;

    DeliveryVehicle *bike=nullptr;
    DeliveryVehicle *truck=nullptr;
    DeliveryVehicle *drone=nullptr;

    for(auto &v : fleet)
    {
        if(v.type == VehicleType::BIKE)
            bike = &v;
        else if(v.type == VehicleType::TRUCK)
            truck = &v;
        else if(v.type == VehicleType::DRONE)
            drone = &v;
    }

    static int bikeCounter=1;
    static int truckCounter=1;
    static int droneCounter=1;

    if(o->priority==Priority::NORMAL)
    {
        if(bike && remainingWeight>0)
        {
            float load=min(remainingWeight,bike->capacity);

            auto newBike=make_unique<DeliveryVehicle>(*bike);
            newBike->id="BIKE_"+to_string(bikeCounter++);

            vehiclesUsed.push_back({move(newBike),load});
            remainingWeight-=load;
        }

        while(remainingWeight>0 && truck)
        {
            float load=min(remainingWeight,truck->capacity);

            auto newTruck=make_unique<DeliveryVehicle>(*truck);
            newTruck->id="TRUCK_"+to_string(truckCounter++);

            vehiclesUsed.push_back({move(newTruck),load});
            remainingWeight-=load;
        }
    }
    else
    {
        while(remainingWeight>0 && drone)
        {
            float load=min(remainingWeight,drone->capacity);

            auto newDrone=make_unique<DeliveryVehicle>(*drone);
            newDrone->id="DRONE_"+to_string(droneCounter++);

            vehiclesUsed.push_back({move(newDrone),load});
            remainingWeight-=load;
        }
    }

    if(vehiclesUsed.empty())
    {
        cout<<RED<<"No suitable vehicles available\n"<<RESET;
        break;
    }

    cout<<CYAN<<"\nVehicles Assigned:\n"<<RESET;

    for(auto &a:vehiclesUsed)
    {
        string type;

        if(a.vehicle->type==VehicleType::BIKE)
            type="BIKE";
        else if(a.vehicle->type==VehicleType::TRUCK)
            type="TRUCK";
        else
            type="DRONE";

        cout<<CYAN<<"Vehicle "<<a.vehicle->id
            <<" ["<<type<<"] "
            <<"Load: "<<a.load<<" kg"<<RESET<<endl;
    }

    hyderabad_warehouse<string>* current = nullptr;

    if(o->routeType == 1)
        current = (amazon) ? amazon.get() : flipkart.get();
    else if(o->routeType == 2)
        current = (myntra) ? myntra.get() : ajio.get();

    if(!current)
    {
        cout<<RED<<"No warehouse owner available\n"<<RESET;
        break;
    }
    int day;
cout << CYAN << "\nDelivery Time (1 Day / 0 Night): " << RESET;
cin >> day;

current->set_time(day);

    cout<<MAGENTA<<"\nDispatching vehicles...\n"<<RESET;

    vector<thread> deliveryThreads;

    firstVehicleDone = false;
    bool firstVehicle=true;

    for(auto &a : vehiclesUsed)
    {
        DeliveryVehicle* v = a.vehicle.get();

        if(firstVehicle)
        {
            firstVehicle=false;

            deliveryThreads.emplace_back([&,v]()
            {
                path_computation<string> path(*current,
                                              v->type,
                                              o->priority);

                if(o->routeType == 1)
                    path.shortest_path(o->source,o->destination);
                else
                    path.Adv_shortest_path(o->source,o->destination);

                v->location = o->destination;

                {
                    lock_guard<mutex> lock(coutMutex);
                    cout<<GREEN<<v->id<<" reached destination\n"<<RESET;
                }

                firstVehicleDone = true;
            });
        }
        else
        {
            deliveryThreads.emplace_back([&,v]()
            {
                while(!firstVehicleDone)
                    this_thread::sleep_for(chrono::milliseconds(100));

              

                this_thread::sleep_for(chrono::seconds(3));

                v->location = o->destination;

                {
                    lock_guard<mutex> lock(coutMutex);
                    cout<<GREEN<<v->id<<" reached destination\n"<<RESET;
                }
            });
        }
    }

    for(auto &t:deliveryThreads)
        t.join();

    cout<<GREEN<<"\nDelivery completed using "
        <<vehiclesUsed.size()<<" vehicles\n"<<RESET;

    orders.erase(
        remove_if(orders.begin(),orders.end(),
        [&](const Order &ord){return ord.orderID==id;}),
        orders.end());

    break;
}

case 11:
{
    cout << "\nSelect Warehouse Network:\n";
    cout << "1. Normal (Amazon / Flipkart)\n";
    cout << "2. Corridor (Myntra / Ajio)\n";

    int opt;
    cin >> opt;

    hyderabad_warehouse<string>* current = nullptr;

    if(opt == 1)
        current = (amazon) ? amazon.get() : flipkart.get();
    else if(opt == 2)
        current = (myntra) ? myntra.get() : ajio.get();
    else
    {
        cout << "Invalid option\n";
        break;
    }

    if(current)
        show_graph(*current);
    else
        cout << "No warehouse available\n";

    break;
}

        default:
            cout << RED << "Invalid menu choice!\n" << RESET;
        }
    }

    return 0;
}
