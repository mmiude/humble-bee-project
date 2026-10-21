
#include <iostream>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>
#include <string>
#include <bits/stdc++.h>
#include <filesystem>
#include <memory>
#include "pico/stdlib.h"
#include <unistd.h>
#include "GPIOPin.h"


GPIOPin::GPIOPin (int pin, bool input, bool invert, bool pullup) : pin(pin), input(input), invert(invert), pullup(pullup) {
    gpio_init(pin);
    if (input == true) {
        gpio_set_dir(pin, GPIO_IN);
    }else {
        gpio_set_dir(pin, GPIO_OUT);
    }
    if (invert == true) {
        gpio_set_inover(pin, GPIO_OVERRIDE_INVERT);
    }
    if (pullup == true) {
        gpio_pull_up(pin);
    }
    stdio_init_all();
}

void GPIOPin::operator()(bool value) {    //overload version: Sets the state of pin. Has no effect when pin is configured as an input
    if (input == false){
        gpio_put(pin, value);
    }
}

void GPIOPin::write(bool value) {   //Sets the state of pin. Has no effect when pin is configured as an input
    if (input == false){
        gpio_put(pin, value);
    }
}

bool GPIOPin::operator()() {    //overload versio: returns the state of the pin (input= pressed or not, output = on or off)(true/false)
    bool state = gpio_get(pin);
    return state;
}

bool GPIOPin::read() {  //returns the state of pin, (input= pressed or not, output = on or off)(true/false).
    bool value = gpio_get(pin);
    return value;
}

int GPIOPin::getPin() const {       //getter, returns the num of pin as int
    return pin;
}

