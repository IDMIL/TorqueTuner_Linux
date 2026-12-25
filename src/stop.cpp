#include <unistd.h>
#include <stdio.h>
#include <cstdlib>

#include <iostream>

#include "moteus.h"

using namespace mjbots;

int main(int argc, char** argv) {
    moteus::Controller::DefaultArgProcess(argc, argv);

    moteus::Controller::Options options;
    auto& pf = options.position_format;
    pf.position = moteus::kIgnore;
    pf.velocity = moteus::kIgnore;
    pf.feedforward_torque = moteus::kFloat;
    pf.kp_scale = moteus::kInt8;
    pf.kd_scale = moteus::kInt8;

    moteus::Controller c(options);

    std::cout<< "stopping the motor" << std::endl;
    ::usleep(10);

    c.SetStop();

    std::cout << "Motor stopped" << std::endl;
    
    return 0;
}