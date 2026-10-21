//
// Created by tuuli on 28/09/2025.
//

#ifndef GPIOPIN_H
#define GPIOPIN_H

class GPIOPin {
private:
    int const pin;
    bool input;
    bool invert;
    bool pullup;

public:
    virtual ~GPIOPin() = default;
    explicit GPIOPin (int pin, bool input, bool invert, bool pullup);   //buttonControllerin contstructor

    bool operator()();
    void operator()(bool);
    int getPin() const;
    bool read();
    void write(bool value);
};


#endif //GPIOPIN_H
