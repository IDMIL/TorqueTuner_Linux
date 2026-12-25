#ifndef INPUT_INCL
#define INPUT_INCL
#include <ostream>
#include <iostream>
#include <atomic>
#include <string>
#include <vector>
#include "servo_vector.hpp"

class Input_Class{
  std::string input_var, input_val;
  float input_float;
  servo_vector* servo_Vector;
  public:
    std::atomic<bool> process;
    std::atomic<bool> effect_stop;
    std::vector<int> effect_switch;
    std::atomic<bool> stream_bool;
    std::atomic<float> position_val;
    std::atomic<float> alpha_value;
    int index = 0;
    Input_Class(servo_vector * sv);
    void run();
};
#endif