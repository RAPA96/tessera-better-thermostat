#iostream>
#include <string>

class BetterThermostat {
private:
    std::string name;
    double currentTemperature;
    double targetTemperature;
    bool heatingOn;

public:
    BetterThermostat(std::string thermostatName, double initialTemp)
        : name(thermostatName), currentTemperature(initialTemp), targetTemperature(20.0), heatingOn(false) {}

    void setTargetTemperature(double temp) {
        targetTemperature = temp;
        updateHeating();
    }

    void setCurrentTemperature(double temp) {
        currentTemperature = temp;
        updateHeating();
    }

    double getCurrentTemperature() const {
        return currentTemperature;
    }

    double getTargetTemperature() const {
        return targetTemperature;
    }

    bool isHeatingOn() const {
        return heatingOn;
    }

    void updateHeating() {
        if (currentTemperature < targetTemperature) {
            heatingOn = true;
        } else {
            heatingOn = false;
        }
    }

    void status() const {
        std::cout << "Termostat [" << name << "] "
                  << "- Trenutna temp: " << currentTemperature << "°C, "
                  << "Željena temp: " << targetTemperature << "°C, "
                  << "Grejanje: " << (heatingOn ? "UKLJUČENO" : "ISKLJUČENO") << "\n";
    }
};
