#include <iostream>
#include <string>
#include <stdexcept>

using namespace std;


class Engine {
protected:
    int internalSpeed;

public:
    Engine() : internalSpeed(0) {}
    virtual ~Engine() {}

    // Called by the Car whenever its speed changes
    virtual void onSpeedChanged(int carSpeed) = 0;

    virtual void increase() { internalSpeed += 1; }
    virtual void decrease() { internalSpeed  = max(0, internalSpeed - 1); }

    virtual string name() const = 0;
    int getInternalSpeed()    const  { return internalSpeed; }
};



class GasolineEngine : public Engine {
public:
    void onSpeedChanged(int carSpeed) override {
        cout << "[GasolineEngine] notified – car speed: "
                  << carSpeed << " km/h\n";
    }
    string name() const override { return "GasolineEngine"; }
};


class ElectronicEngine : public Engine {
public:
    void onSpeedChanged(int carSpeed) override {
        cout << "[ElectronicEngine] notified – car speed: "
                  << carSpeed << " km/h\n";
    }
    string name() const override { return "ElectronicEngine"; }
};


class MixedHybridEngine : public Engine {
private:
    GasolineEngine  gasEngine;
    ElectronicEngine electricEngine;

    Engine* activeEngine(int carSpeed) {
        return (carSpeed < 50) ? static_cast<Engine*>(&electricEngine)
                               : static_cast<Engine*>(&gasEngine);
    }

public:
    void onSpeedChanged(int carSpeed) override {
        Engine* active = activeEngine(carSpeed);
        cout << "[MixedHybridEngine] delegating to "
                  << active->name()
                  << " – car speed: " << carSpeed << " km/h\n";
        active->onSpeedChanged(carSpeed);
    }

    void increase() override { activeEngine(internalSpeed)->increase(); }
    void decrease() override { activeEngine(internalSpeed)->decrease(); }

    string name() const override { return "MixedHybridEngine"; }
};


class Car {
private:
    static const int MAX_SPEED   = 200;
    static const int SPEED_STEP  =  20;

    Engine* engine;
    int     speed;
    bool    running;

    void notifyEngine() {
        engine->onSpeedChanged(speed);
    }

public:
    explicit Car(Engine* e) : engine(e), speed(0), running(false) {}
    ~Car() { delete engine; }   // Car owns the engine

    // Replace engine (factory utility) – car must be stopped first
    void setEngine(Engine* newEngine) {
        if (running)
            throw logic_error("Cannot replace engine while car is running.");
        delete engine;
        engine = newEngine;
        cout << "Engine replaced with: " << engine->name() << "\n";
    }

    void start() {
        if (running) { cout << "Car is already running.\n"; return; }
        speed   = 0;
        running = true;
        cout << "Car started with " << engine->name() << ".\n";
        notifyEngine();
    }

    void stop() {
        if (!running) { cout << "Car is already stopped.\n"; return; }
        if (speed != 0) {
            cout << "Cannot stop – bring speed to 0 first (current: "
                      << speed << " km/h).\n";
            return;
        }
        running = false;
        cout << "Car stopped.\n";
    }

    void accelerate() {
        if (!running) { cout << "Start the car first.\n"; return; }
        if (speed >= MAX_SPEED) {
            cout << "Already at maximum speed (" << MAX_SPEED << " km/h).\n";
            return;
        }
        speed += SPEED_STEP;
        cout << "Accelerating → " << speed << " km/h\n";
        notifyEngine();
    }

    void brake() {
        if (!running) { cout << "Car is not running.\n"; return; }
        if (speed <= 0) {
            cout << "Already at 0 km/h.\n";
            return;
        }
        speed -= SPEED_STEP;
        cout << "Braking → " << speed << " km/h\n";
        notifyEngine();
    }

    int  getSpeed()    const { return speed;   }
    bool isRunning()   const { return running; }
    string engineName() const { return engine->name(); }
};



enum class EngineType { Gasoline, Electronic, Hybrid };

class CarFactory {
public:
    // Create a brand-new car with the chosen engine type
    static Car* createCar(EngineType type) {
        return new Car(buildEngine(type));
    }

    // Swap the engine on an existing car
    static void replaceEngine(Car* car, EngineType type) {
        car->setEngine(buildEngine(type));
    }

private:
    static Engine* buildEngine(EngineType type) {
        switch (type) {
            case EngineType::Gasoline:    return new GasolineEngine();
            case EngineType::Electronic:  return new ElectronicEngine();
            case EngineType::Hybrid:      return new MixedHybridEngine();
        }
        throw invalid_argument("Unknown engine type.");
    }
};



static void section(const string& title) {
    cout << "\n══════════════════════════════════════\n"
              << "  " << title
              << "\n══════════════════════════════════════\n";
}



int main() {

    // ── 1. Gasoline Car ──────────────────────
    section("1. Gasoline Car");
    Car* gasCar = CarFactory::createCar(EngineType::Gasoline);
    gasCar->start();
    gasCar->accelerate();   // 20
    gasCar->accelerate();   // 40
    gasCar->brake();        // 20
    gasCar->brake();        // 0
    gasCar->stop();
    delete gasCar;

    // ── 2. Electric Car ─────────────────────
    section("2. Electric Car");
    Car* elCar = CarFactory::createCar(EngineType::Electronic);
    elCar->start();
    elCar->accelerate();    // 20
    elCar->accelerate();    // 40
    elCar->brake();         // 20
    elCar->brake();         // 0
    elCar->stop();
    delete elCar;

    // ── 3. Hybrid Car (threshold demo) ──────
    section("3. Hybrid Car – Electric below 50, Gas at 50+");
    Car* hybridCar = CarFactory::createCar(EngineType::Hybrid);
    hybridCar->start();         // 0  → electric
    hybridCar->accelerate();    // 20 → electric
    hybridCar->accelerate();    // 40 → electric
    hybridCar->accelerate();    // 60 → gas (crosses threshold)
    hybridCar->accelerate();    // 80 → gas
    hybridCar->brake();         // 60 → gas
    hybridCar->brake();         // 40 → electric
    hybridCar->brake();         // 20 → electric
    hybridCar->brake();         // 0
    hybridCar->stop();

    // ── 4. Replace engine on existing car ───
    section("4. Engine Replacement (Hybrid → Gasoline)");
    CarFactory::replaceEngine(hybridCar, EngineType::Gasoline);
    hybridCar->start();
    hybridCar->accelerate();    // now runs on gasoline
    hybridCar->brake();
    hybridCar->stop();
    delete hybridCar;

    // ── 5. Edge cases ────────────────────────
    section("5. Edge Cases");
    Car* edge = CarFactory::createCar(EngineType::Gasoline);

    cout << "\n-- Try to stop without starting:\n";
    edge->stop();

    cout << "\n-- Try to stop while moving:\n";
    edge->start();
    edge->accelerate();   // 20
    edge->stop();         // should refuse

    cout << "\n-- Hit max speed (200 km/h):\n";
    for (int i = 0; i < 10; ++i) edge->accelerate();  // already at 20; 9 more = 200
    edge->accelerate();   // already at max

    cout << "\n-- Brake to 0 then stop:\n";
    for (int i = 0; i < 10; ++i) edge->brake();
    edge->stop();

    delete edge;

    return 0;
}