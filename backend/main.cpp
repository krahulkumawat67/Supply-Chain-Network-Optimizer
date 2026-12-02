
#include <iostream>
#include <limits>
#include "Network.h"
#include "Optimizer.h"
#include "Report.h"

using namespace std;

int main() {
    SupplyChainNetwork network;
    MinCostFlowOptimizer optimizer;
    ReportGenerator report;

    int choice;

    do {
        cout << "\n====================================\n";
        cout << "   SUPPLY CHAIN NETWORK OPTIMIZER\n";
        cout << "====================================\n";

        cout << "1. Add Factory\n";
        cout << "2. Add Warehouse\n";
        cout << "3. Add Retail Store\n";
        cout << "4. Add Transportation Route\n";
        cout << "5. Display Network\n";
        cout << "6. Display Routes\n";
        cout << "7. Display Adjacency List\n";
        cout << "8. Display Network Summary\n";
        cout << "9. Optimize Supply Chain\n";
        cout << "10. Generate Detailed Report\n";
        cout << "11. Save Network\n";
        cout << "12. Load Network\n";
        cout << "0. Exit\n";

        cout << "\nEnter your choice: ";
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input!\n";
            continue;
        }

        string name;
        int value, source, destination, cost, capacity;

        switch (choice) {

            case 1:
                cout << "Enter factory name: ";
                getline(cin >> ws, name);

                cout << "Enter production capacity: ";
                cin >> value;

                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid input!\n";
                    break;
                }

                network.addFactory(name, value);
                break;

            case 2:
                cout << "Enter warehouse name: ";
                getline(cin >> ws, name);

                cout << "Enter storage capacity: ";
                cin >> value;

                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid input!\n";
                    break;
                }

                network.addWarehouse(name, value);
                break;

            case 3:
                cout << "Enter store name: ";
                getline(cin >> ws, name);

                cout << "Enter product demand: ";
                cin >> value;

                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid input!\n";
                    break;
                }

                network.addRetailStore(name, value);
                break;

            case 4:
                cout << "Enter source location ID: ";
                cin >> source;

                cout << "Enter destination location ID: ";
                cin >> destination;

                cout << "Enter transportation cost per unit: ";
                cin >> cost;

                cout << "Enter route capacity: ";
                cin >> capacity;

                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid input!\n";
                    break;
                }

                network.addRoute(source, destination, cost, capacity);
                break;

            case 5:
                network.displayNetwork();
                break;

            case 6:
                network.displayRoutes();
                break;

            case 7:
                network.displayAdjacencyList();
                break;

            case 8:
                network.displaySummary();
                break;

            case 9:
                optimizer.optimize(network);
                break;

            case 10:
                report.generateReport(network, optimizer);
                break;

            case 11:
                network.saveToFile("network.txt");
                break;

            case 12:
                if (network.loadFromFile("network.txt")) {
                    cout << "Network loaded successfully!\n";
                    cout << "Run optimization again to update results.\n";
                }
                break;

            case 0:
                cout << "Exiting program...\n";
                break;

            default:
                cout << "Invalid choice!\n";
        }

    } while (choice != 0);

    return 0;
}