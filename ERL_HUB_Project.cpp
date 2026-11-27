#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstring>
#include <cmath>
#include <limits>

using namespace std;

namespace ReliefOps {

class CargoOverweightException : public exception {
public:
    const char* what() const noexcept override {
        return "Cargo weight exceeds vehicle capacity.";
    }
};

class FuelDepletionException : public exception {
public:
    const char* what() const noexcept override {
        return "Vehicle does not have enough fuel for this route.";
    }
};

class DamagedCorridorException : public exception {
public:
    const char* what() const noexcept override {
        return "The selected route is damaged or unavailable.";
    }
};

class InventoryException : public exception {
public:
    const char* what() const noexcept override {
        return "Invalid quantity or insufficient inventory.";
    }
};

inline double calculateDistance(double x1, double y1, double x2, double y2) {
    return sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2));
}

inline double calculatePayload(double unitWeight, int quantity) {
    return unitWeight * quantity;
}

ostream& tableHeader(ostream& out) {
    out << left << setw(18) << "MISSION"
        << setw(18) << "DESTINATION"
        << setw(12) << "PRIORITY";
    return out;
}

namespace Inventory {

class IncidentCommander;

class ReliefCargo {
private:
    string name;
    int quantity;
    double unitWeight;
    int priority;
    int* batchCodes;
    int batchCount;

    static int totalCargoObjects;

    friend class IncidentCommander;

public:
    ReliefCargo()
        : name("Unspecified"), quantity(0), unitWeight(0.0),
          priority(1), batchCodes(new int[2]{0, 0}), batchCount(2) {
        ++totalCargoObjects;
    }

    ReliefCargo(const string& cargoName, int qty, double weight, int level)
        : name(cargoName), quantity(qty), unitWeight(weight),
          priority(level), batchCodes(new int[2]{101, 102}), batchCount(2) {
        if (qty < 0 || weight < 0 || level < 1 || level > 10) {
            delete[] batchCodes;
            throw InventoryException();
        }
        ++totalCargoObjects;
    }

    ReliefCargo(const ReliefCargo& other)
        : name(other.name), quantity(other.quantity),
          unitWeight(other.unitWeight), priority(other.priority),
          batchCodes(new int[other.batchCount]), batchCount(other.batchCount) {
        for (int i = 0; i < batchCount; ++i)
            batchCodes[i] = other.batchCodes[i];
        ++totalCargoObjects;
    }

    ReliefCargo& operator=(const ReliefCargo& other) {
        if (this != &other) {
            int* newCodes = new int[other.batchCount];
            for (int i = 0; i < other.batchCount; ++i)
                newCodes[i] = other.batchCodes[i];

            delete[] batchCodes;
            batchCodes = newCodes;
            batchCount = other.batchCount;
            name = other.name;
            quantity = other.quantity;
            unitWeight = other.unitWeight;
            priority = other.priority;
        }
        return *this;
    }

    ~ReliefCargo() {
        delete[] batchCodes;
        --totalCargoObjects;
    }

    const string& getName() const { return name; }
    int getQuantity() const { return quantity; }
    double getUnitWeight() const { return unitWeight; }
    int getPriority() const { return priority; }
    double getTotalWeight() const { return calculatePayload(unitWeight, quantity); }

    int& quantityReference() { return quantity; }

    ReliefCargo& operator+=(int amount) {
        if (amount <= 0) throw InventoryException();
        quantity += amount;
        return *this;
    }

    ReliefCargo& operator-=(int amount) {
        if (amount <= 0 || amount > quantity) throw InventoryException();
        quantity -= amount;
        return *this;
    }

    bool operator==(const ReliefCargo& other) const {
        return name == other.name;
    }

    bool operator>(const ReliefCargo& other) const {
        return priority > other.priority;
    }

    static int getTotalCargoObjects() {
        return totalCargoObjects;
    }

    friend ostream& operator<<(ostream& out, const ReliefCargo& cargo) {
        out << left << setw(22) << cargo.name
            << setw(10) << cargo.quantity
            << setw(12) << cargo.unitWeight
            << setw(10) << cargo.priority;
        return out;
    }

    friend istream& operator>>(istream& in, ReliefCargo& cargo) {
        cout << "Enter cargo name (one word): ";
        in >> cargo.name;
        cout << "Enter quantity: ";
        in >> cargo.quantity;
        cout << "Enter unit weight in kg: ";
        in >> cargo.unitWeight;
        cout << "Enter priority (1-10): ";
        in >> cargo.priority;

        if (!in || cargo.quantity < 0 || cargo.unitWeight < 0 ||
            cargo.priority < 1 || cargo.priority > 10) {
            in.setstate(ios::failbit);
        }
        return in;
    }
};

int ReliefCargo::totalCargoObjects = 0;

class DistributionDepot {
private:
    int depotId;
    string depotName;
    string location;
    vector<ReliefCargo> stock;

public:
    DistributionDepot(int id = 1, const string& name = "Central Depot",
                      const string& place = "Relief Zone")
        : depotId(id), depotName(name), location(place) {}

    int getId() const { return depotId; }
    const string& getName() const { return depotName; }

    void restock(const ReliefCargo& cargo) {
        for (auto& item : stock) {
            if (item == cargo) {
                item += cargo.getQuantity();
                return;
            }
        }
        stock.push_back(cargo);
    }

    void dispatchCargo(const string& cargoName, int amount) {
        for (auto& item : stock) {
            if (item.getName() == cargoName) {
                item -= amount;
                return;
            }
        }
        throw InventoryException();
    }

    int available(const string& cargoName) const {
        for (const auto& item : stock)
            if (item.getName() == cargoName) return item.getQuantity();
        return 0;
    }

    DistributionDepot& operator+=(const ReliefCargo& cargo) {
        restock(cargo);
        return *this;
    }

    DistributionDepot& operator-=(const ReliefCargo& cargo) {
        dispatchCargo(cargo.getName(), cargo.getQuantity());
        return *this;
    }

    bool operator==(const DistributionDepot& other) const {
        return depotId == other.depotId;
    }

    void displayStock() const {
        cout << "\nDepot: " << depotName << " | Location: " << location << "\n";
        cout << left << setw(22) << "SUPPLY" << setw(10) << "QUANTITY"
             << setw(12) << "KG/UNIT" << setw(10) << "PRIORITY" << "\n";
        for (const auto& item : stock) cout << item << "\n";
    }
};

class IncidentCommander {
public:
    void emergencyTriageOverride(ReliefCargo& cargo, int amount) {
        if (amount <= 0 || amount > cargo.quantity)
            throw InventoryException();

        cout << "\nCOMMANDER ACCESS: overriding normal allocation rules for "
             << cargo.name << ".\n";
        cargo.quantity -= amount;
    }

    void auditPrivateCargo(const ReliefCargo& cargo) const {
        cout << "\n[PRIVATE AUDIT] " << cargo.name
             << " | Stock: " << cargo.quantity
             << " | Priority: " << cargo.priority << "\n";
    }
};

void allocateSupply(ReliefCargo& cargo, int amount) {
    cargo -= amount;
    cout << amount << " units of " << cargo.getName()
         << " allocated successfully.\n";
}

void allocateSupply(ReliefCargo& cargo, int amount, int emergencyLevel) {
    if (emergencyLevel < 8) {
        cout << "Emergency level is too low for priority allocation.\n";
        return;
    }
    cout << "High-priority medical allocation approved.\n";
    allocateSupply(cargo, amount);
}

} // namespace Inventory

namespace Logistics {

using Inventory::ReliefCargo;

class GPSBeacon {
private:
    double x;
    double y;
public:
    GPSBeacon(double px = 0, double py = 0) : x(px), y(py) {}
    double distanceTo(double dx, double dy) const {
        return calculateDistance(x, y, dx, dy);
    }
    void setPosition(double px, double py) { x = px; y = py; }
};

class EmergencyLifeSupportUnit {
private:
    bool operational;
public:
    EmergencyLifeSupportUnit(bool state = true) : operational(state) {}
    bool isOperational() const { return operational; }
    void setOperational(bool state) { operational = state; }
};

class ReliefVehicle {
private:
    string vehicleId;
    double capacityKg;
    double fuel;
    double x;
    double y;
    ReliefCargo* manifest;
    int manifestSize;

    static int operationalVehicles;
    static double totalDispatchedTonnage;

protected:
    GPSBeacon gps;
    EmergencyLifeSupportUnit lifeSupport;

    void setVehiclePosition(double px, double py) {
        x = px;
        y = py;
        gps.setPosition(px, py);
    }

public:
    ReliefVehicle(const string& id = "UNASSIGNED", double capacity = 1000,
                  double fuelAmount = 100, double px = 0, double py = 0)
        : vehicleId(id), capacityKg(capacity), fuel(fuelAmount),
          x(px), y(py), manifest(nullptr), manifestSize(0),
          gps(px, py), lifeSupport(true) {
        ++operationalVehicles;
    }

    ReliefVehicle(const ReliefVehicle& other)
        : vehicleId(other.vehicleId), capacityKg(other.capacityKg),
          fuel(other.fuel), x(other.x), y(other.y),
          manifest(new ReliefCargo[other.manifestSize]),
          manifestSize(other.manifestSize), gps(other.gps),
          lifeSupport(other.lifeSupport) {
        for (int i = 0; i < manifestSize; ++i)
            manifest[i] = other.manifest[i];
        ++operationalVehicles;
    }

    ReliefVehicle& operator=(const ReliefVehicle& other) {
        if (this != &other) {
            ReliefCargo* copy = new ReliefCargo[other.manifestSize];
            for (int i = 0; i < other.manifestSize; ++i)
                copy[i] = other.manifest[i];
            delete[] manifest;
            manifest = copy;
            manifestSize = other.manifestSize;
            vehicleId = other.vehicleId;
            capacityKg = other.capacityKg;
            fuel = other.fuel;
            x = other.x;
            y = other.y;
            gps = other.gps;
            lifeSupport = other.lifeSupport;
        }
        return *this;
    }

    virtual ~ReliefVehicle() {
        delete[] manifest;
        --operationalVehicles;
    }

    virtual string vehicleType() const = 0;
    virtual double routeMultiplier() const = 0;

    virtual double evaluateRoute(double destinationX, double destinationY,
                                 bool corridorDamaged = false) const {
        if (corridorDamaged) throw DamagedCorridorException();
        return gps.distanceTo(destinationX, destinationY) * routeMultiplier();
    }

    void loadCargo(const ReliefCargo& cargo) {
        double newWeight = cargo.getTotalWeight();
        double currentWeight = 0;
        for (int i = 0; i < manifestSize; ++i)
            currentWeight += manifest[i].getTotalWeight();

        if (currentWeight + newWeight > capacityKg)
            throw CargoOverweightException();

        ReliefCargo* updated = new ReliefCargo[manifestSize + 1];
        for (int i = 0; i < manifestSize; ++i)
            updated[i] = manifest[i];
        updated[manifestSize] = cargo;
        delete[] manifest;
        manifest = updated;
        ++manifestSize;
        totalDispatchedTonnage += newWeight / 1000.0;
    }

    void travel(double destinationX, double destinationY,
                bool corridorDamaged = false) {
        double distance = evaluateRoute(destinationX, destinationY, corridorDamaged);
        double requiredFuel = distance * 0.5;
        if (requiredFuel > fuel) throw FuelDepletionException();
        fuel -= requiredFuel;
        setVehiclePosition(destinationX, destinationY);
    }

    double currentLoad() const {
        double total = 0;
        for (int i = 0; i < manifestSize; ++i)
            total += manifest[i].getTotalWeight();
        return total;
    }

    double getCapacity() const { return capacityKg; }
    double getFuel() const { return fuel; }
    const string& getId() const { return vehicleId; }

    void display() const {
        cout << left << setw(16) << vehicleId
             << setw(22) << vehicleType()
             << setw(12) << capacityKg
             << setw(12) << currentLoad()
             << setw(10) << fuel << "\n";
    }

    static int getOperationalVehicles() { return operationalVehicles; }
    static double getTotalDispatchedTonnage() { return totalDispatchedTonnage; }
};

int ReliefVehicle::operationalVehicles = 0;
double ReliefVehicle::totalDispatchedTonnage = 0.0;

class AerialTransport : public virtual ReliefVehicle {
public:
    AerialTransport(const string& id = "AIR-01", double cap = 500,
                    double fuelAmount = 100)
        : ReliefVehicle(id, cap, fuelAmount) {}
    double routeMultiplier() const override { return 1.0; }
};

class GroundConvoy : public virtual ReliefVehicle {
public:
    GroundConvoy(const string& id = "GROUND-01", double cap = 3000,
                 double fuelAmount = 100)
        : ReliefVehicle(id, cap, fuelAmount) {}
    double routeMultiplier() const override { return 1.25; }
};

class AmphibiousCraft : public virtual ReliefVehicle {
public:
    AmphibiousCraft(const string& id = "BOAT-01", double cap = 1500,
                    double fuelAmount = 100)
        : ReliefVehicle(id, cap, fuelAmount) {}
    double routeMultiplier() const override { return 1.5; }
};

class Helicopter : public AerialTransport {
public:
    Helicopter(const string& id, double cap, double fuelAmount)
        : ReliefVehicle(id, cap, fuelAmount),
          AerialTransport(id, cap, fuelAmount) {}
    string vehicleType() const override { return "Helicopter"; }
};

class ReliefTruck : public GroundConvoy {
public:
    ReliefTruck(const string& id, double cap, double fuelAmount)
        : ReliefVehicle(id, cap, fuelAmount),
          GroundConvoy(id, cap, fuelAmount) {}
    string vehicleType() const override { return "Ground Truck"; }
};

class RescueBoat : public AmphibiousCraft {
public:
    RescueBoat(const string& id, double cap, double fuelAmount)
        : ReliefVehicle(id, cap, fuelAmount),
          AmphibiousCraft(id, cap, fuelAmount) {}
    string vehicleType() const override { return "Amphibious Boat"; }
};

class HybridMedicalVehicle : public GroundConvoy, public AmphibiousCraft {
public:
    HybridMedicalVehicle(const string& id, double cap, double fuelAmount)
        : ReliefVehicle(id, cap, fuelAmount),
          GroundConvoy(id, cap, fuelAmount),
          AmphibiousCraft(id, cap, fuelAmount) {}
    string vehicleType() const override { return "Hybrid Medical Unit"; }
    double routeMultiplier() const override { return 1.1; }
};

struct Mission {
    int id;
    string name;
    string destination;
    int priority;
    double x;
    double y;

    bool operator<(const Mission& other) const {
        return priority < other.priority;
    }
};

template <typename T>
class PriorityDispatchQueue {
private:
    vector<T> items;
public:
    void push(const T& item) {
        items.push_back(item);
        sort(items.begin(), items.end());
    }

    bool empty() const { return items.empty(); }

    T pop() {
        if (items.empty()) throw runtime_error("Dispatch queue is empty.");
        T highest = items.back();
        items.pop_back();
        return highest;
    }

    size_t size() const { return items.size(); }
};

struct UrgencyFirst {
    bool operator()(const Mission& a, const Mission& b) const {
        return a.priority > b.priority;
    }
};

class IncidentLogger {
private:
    string filename;

    struct IncidentRecord {
        int missionId;
        char missionName[40];
        char destination[40];
        int priority;
        double distance;
    };

public:
    IncidentLogger(const string& file = "relief_incidents.dat")
        : filename(file) {}

    void appendIncident(const Mission& mission, double distance) {
        fstream file(filename, ios::binary | ios::in | ios::out);
        if (!file) {
            ofstream createFile(filename, ios::binary);
            createFile.close();
            file.open(filename, ios::binary | ios::in | ios::out);
        }

        if (!file) throw runtime_error("Unable to open incident log.");

        IncidentRecord record{};
        record.missionId = mission.id;
        strncpy(record.missionName, mission.name.c_str(), sizeof(record.missionName) - 1);
        strncpy(record.destination, mission.destination.c_str(), sizeof(record.destination) - 1);
        record.priority = mission.priority;
        record.distance = distance;

        file.seekp(0, ios::end);
        streampos oldPosition = file.tellp();
        file.write(reinterpret_cast<const char*>(&record), sizeof(record));
        file.flush();

        if (!file) {
            file.clear();
            file.seekp(oldPosition);
            file.close();
            throw runtime_error("Incident write failed; transaction was not committed.");
        }
        file.close();
    }

    void updatePriorityTransaction(size_t recordIndex, int newPriority) {
        if (newPriority < 1 || newPriority > 10)
            throw runtime_error("Priority must be between 1 and 10.");

        fstream file(filename, ios::binary | ios::in | ios::out);
        if (!file) throw runtime_error("Incident log does not exist.");

        IncidentRecord previous{};
        streampos position = static_cast<streamoff>(recordIndex * sizeof(IncidentRecord));

        file.seekg(position);
        file.read(reinterpret_cast<char*>(&previous), sizeof(previous));
        if (!file) {
            file.close();
            throw runtime_error("Incident record not found.");
        }

        IncidentRecord updated = previous;
        updated.priority = newPriority;

        file.clear();
        file.seekp(position);
        file.write(reinterpret_cast<const char*>(&updated), sizeof(updated));
        file.flush();

        if (!file) {
            file.clear();
            file.seekp(position);
            file.write(reinterpret_cast<const char*>(&previous), sizeof(previous));
            file.flush();
            file.close();
            throw runtime_error("Update failed; previous record restored.");
        }
        file.close();
    }

    void displayIncidents() const {
        ifstream file(filename, ios::binary);
        if (!file) {
            cout << "\nNo incident records found.\n";
            return;
        }

        IncidentRecord record{};
        cout << "\n--- SAVED INCIDENT HISTORY ---\n";
        cout << left << setw(8) << "ID" << setw(20) << "MISSION"
             << setw(20) << "DESTINATION" << setw(10) << "PRIORITY"
             << "DISTANCE\n";

        while (file.read(reinterpret_cast<char*>(&record), sizeof(record))) {
            cout << left << setw(8) << record.missionId
                 << setw(20) << record.missionName
                 << setw(20) << record.destination
                 << setw(10) << record.priority
                 << record.distance << "\n";
        }
    }
};

} // namespace Logistics
} // namespace ReliefOps

using namespace ReliefOps;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::Logistics;

void showMenu() {
    cout << "\n\n========== ERL-HUB MAIN MENU ==========\n";
    cout << "1. Display inventory\n";
    cout << "2. Restock inventory\n";
    cout << "3. Register/display vehicles\n";
    cout << "4. Create and dispatch emergency mission\n";
    cout << "5. Display saved incident history\n";
    cout << "6. Demonstrate commander audit\n";
    cout << "7. Display system statistics\n";
    cout << "0. Exit\n";
    cout << "Enter choice: ";
}

int main() {
    DistributionDepot centralDepot(1, "Central Relief Depot", "North Zone");

    ReliefCargo water("Water", 500, 1.0, 8);
    ReliefCargo food("Food-Kit", 300, 2.0, 7);
    ReliefCargo medicine("Medicine", 150, 0.5, 10);
    ReliefCargo blanket("Blanket", 200, 1.5, 5);

    centralDepot += water;
    centralDepot += food;
    centralDepot += medicine;
    centralDepot += blanket;

    IncidentCommander commander;
    IncidentLogger logger;

    ReliefTruck truck("TRK-101", 3000, 200);
    Helicopter helicopter("HEL-201", 600, 150);
    RescueBoat boat("BOT-301", 1800, 120);
    HybridMedicalVehicle hybrid("HYB-401", 1200, 180);

    vector<ReliefVehicle*> fleet = {&truck, &helicopter, &boat, &hybrid};
    unordered_map<string, ReliefVehicle*> vehicleRegistry;
    for (auto* vehicle : fleet)
        vehicleRegistry[vehicle->getId()] = vehicle;

    PriorityDispatchQueue<Mission> dispatchQueue;
    vector<Mission> missionHistory;

    int choice;
    int nextMissionId = 1;

    do {
        showMenu();

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter a menu number.\n";
            continue;
        }

        try {
            if (choice == 1) {
                centralDepot.displayStock();
            }
            else if (choice == 2) {
                ReliefCargo newCargo;
                cin >> newCargo;
                centralDepot += newCargo;
                cout << "Inventory restocked successfully.\n";
            }
            else if (choice == 3) {
                cout << "\n--- REGISTERED VEHICLES ---\n";
                cout << left << setw(16) << "VEHICLE ID"
                     << setw(22) << "TYPE" << setw(12) << "CAPACITY"
                     << setw(12) << "LOAD" << setw(10) << "FUEL" << "\n";
                for_each(fleet.begin(), fleet.end(),
                         [](ReliefVehicle* vehicle) { vehicle->display(); });
            }
            else if (choice == 4) {
                Mission mission{};
                mission.id = nextMissionId++;

                cout << "Enter mission name (one word): ";
                cin >> mission.name;
                cout << "Enter destination (one word): ";
                cin >> mission.destination;
                cout << "Enter emergency priority (1-10): ";
                cin >> mission.priority;
                cout << "Enter destination X coordinate: ";
                cin >> mission.x;
                cout << "Enter destination Y coordinate: ";
                cin >> mission.y;

                if (!cin || mission.priority < 1 || mission.priority > 10)
                    throw runtime_error("Invalid mission details.");

                dispatchQueue.push(mission);
                missionHistory.push_back(mission);

                cout << "Mission added to priority dispatch queue.\n";
                cout << "Dispatching highest-priority pending mission...\n";

                Mission selected = dispatchQueue.pop();

                cout << "\nAvailable vehicles:\n";
                for (auto* vehicle : fleet) vehicle->display();

                cout << "Choose vehicle ID (TRK-101 / HEL-201 / BOT-301 / HYB-401): ";
                string vehicleId;
                cin >> vehicleId;

                if (vehicleRegistry.find(vehicleId) == vehicleRegistry.end())
                    throw runtime_error("Vehicle ID not found.");

                ReliefVehicle* selectedVehicle = vehicleRegistry[vehicleId];

                string cargoName;
                int quantity;
                cout << "Enter cargo name (Water/Food-Kit/Medicine/Blanket): ";
                cin >> cargoName;
                cout << "Enter quantity to load: ";
                cin >> quantity;

                int availableStock = centralDepot.available(cargoName);
                if (quantity <= 0 || quantity > availableStock)
                    throw InventoryException();

                ReliefCargo cargoForVehicle;
                if (cargoName == "Water") cargoForVehicle = ReliefCargo("Water", quantity, 1.0, 8);
                else if (cargoName == "Food-Kit") cargoForVehicle = ReliefCargo("Food-Kit", quantity, 2.0, 7);
                else if (cargoName == "Medicine") cargoForVehicle = ReliefCargo("Medicine", quantity, 0.5, 10);
                else if (cargoName == "Blanket") cargoForVehicle = ReliefCargo("Blanket", quantity, 1.5, 5);
                else throw InventoryException();

                selectedVehicle->loadCargo(cargoForVehicle);

                bool damaged;
                cout << "Is the route damaged? (1 = Yes, 0 = No): ";
                cin >> damaged;

                double distance = selectedVehicle->evaluateRoute(
                    selected.x, selected.y, damaged);

                selectedVehicle->travel(selected.x, selected.y, damaged);
                centralDepot.dispatchCargo(cargoName, quantity);
                logger.appendIncident(selected, distance);

                cout << "\nMISSION DISPATCHED SUCCESSFULLY!\n";
                cout << "Mission: " << selected.name
                     << "\nVehicle: " << selectedVehicle->getId()
                     << "\nRoute distance: " << distance
                     << "\nCargo weight: " << cargoForVehicle.getTotalWeight()
                     << " kg\n";
            }
            else if (choice == 5) {
                logger.displayIncidents();
            }
            else if (choice == 6) {
                commander.auditPrivateCargo(medicine);
                cout << "Use the commander override only for authorized emergency triage.\n";
            }
            else if (choice == 7) {
                cout << "\n--- SYSTEM STATISTICS ---\n";
                cout << "Active vehicles: " << ReliefVehicle::getOperationalVehicles() << "\n";
                cout << "Total cargo objects: " << ReliefCargo::getTotalCargoObjects() << "\n";
                cout << "Dispatched cargo tonnage: "
                     << ReliefVehicle::getTotalDispatchedTonnage() << " tonnes\n";

                vector<Mission> sortedMissions = missionHistory;
                sort(sortedMissions.begin(), sortedMissions.end(), UrgencyFirst());
                cout << "\n--- MISSIONS SORTED BY URGENCY ---\n";
                tableHeader(cout) << "\n";
                for (const auto& mission : sortedMissions) {
                    cout << left << setw(18) << mission.name
                         << setw(18) << mission.destination
                         << setw(12) << mission.priority << "\n";
                }
            }
            else if (choice == 0) {
                cout << "Exiting ERL-HUB. Stay safe!\n";
            }
            else {
                cout << "Invalid menu choice.\n";
            }
        }
        catch (const exception& error) {
            cout << "\nOPERATION FAILED: " << error.what() << "\n";
        }

    } while (choice != 0);

    return 0;
}
