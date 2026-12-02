# SCNO — Supply Chain Network Optimizer

A C++14+ OOP web application with role-based workspaces and a min-cost maximum-flow optimization engine.

## Requirements
- Windows 10/11
- MinGW-w64 g++ with C++14 support (or another C++14-compatible compiler). MinGW-w64 GCC 10+ is recommended; older MinGW.org GCC 6.3 may be unreliable with the HTTP server.
- No Node.js / npm required. Frontend is plain HTML, CSS and JavaScript.

## Run on Windows
1. Extract the complete `SupplyChainWeb` folder.
2. Open `backend` in File Explorer.
3. Double-click `build.bat` once to compile.
4. Double-click `run.bat` to start the backend.
5. Open http://localhost:8080 in your browser.

Or use a terminal:
```powershell
cd SupplyChainWeb\backend
g++ -std=c++14 -O2 -pthread server.cpp -o server.exe
.\server.exe
```
Keep the terminal open while using the application.

## Demo credentials
| Role | Username | Password |
|---|---|---|
| Administrator | `admin` | `admin123` |
| Analyst | `analyst` | `analyst123` |
| Factory Manager | `factory` | `factory123` |
| Warehouse Manager | `warehouse` | `warehouse123` |
| Store Manager | `store` | `store123` |

Manager accounts are assigned to the first matching facility when the user database is first created. The demo network contains two factories, two warehouses and three retail clusters.

## Main features
- Abstract `Location` base class and concrete Factory, Warehouse and RetailStore classes.
- Route model with capacities, costs and active/closed state.
- Supply-chain network graph with validation and persistence.
- Min-cost maximum-flow using successive shortest augmenting paths (SPFA).
- Warehouse throughput and handling cost constraints; warehouse stock is an additional supply source.
- What-if simulation with demand/supply multipliers and closed routes/locations.
- Role-based access checks in the C++ API.
- User management and an append-only audit log.
- Separate Admin, Analyst, Factory Manager, Warehouse Manager and Store Manager workspaces.

## OOP concepts demonstrated
- Abstraction: `Location` and `User` are abstract base classes.
- Inheritance: specialized locations and user roles derive from base classes.
- Runtime polymorphism: virtual methods and `dynamic_cast` for type-specific behavior.
- Encapsulation: private state and public accessors/mutators.
- Composition: `SupplyChainNetwork` owns locations and routes.
- Factory method: `makeUser()` constructs the correct user subclass.

## Important educational limitations
This is a college-project demonstration, not production-grade identity or supply-chain software. The password hash is a lightweight educational FNV-1a hash, not a password KDF. Replace it with Argon2id/bcrypt, add TLS, secure cookies/session expiry, CSRF protections, input rate limits and stronger persistent storage before real deployment. Demo credentials must be changed before any public deployment.

The solver currently assumes a single commodity, integer unit quantities, nonnegative forward route/handling costs, and the Factory → Warehouse → Retail Store topology. Results are valid for that model, not a general multi-commodity logistics optimizer.
