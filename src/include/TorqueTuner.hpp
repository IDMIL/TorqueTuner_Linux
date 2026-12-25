#include "moteus.h"
// #include <key_input_class.hpp>
// #include "Haptic_Gestures.hpp"
#include "Haptic_Gestures_Library.hpp"

/*
Timing Code adapted from https://github.com/mjbots/moteus/blob/main/lib/cpp/examples/bandwidth_test.cc
    TODO: Include at some point APACHE License format?
*/
    
#ifdef TIMED
namespace {
    // A simple way to get the current time accurately as a double.
    static double GetNow() {
      struct timespec ts = {};
      ::clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
      return static_cast<double>(ts.tv_sec) +
          static_cast<double>(ts.tv_nsec) / 1e9;
    }
}
#endif

using namespace mjbots;

class TorqueTuner {
  private:

  public:
    // used for OSC
    // std::atomic<double> motor_angle{0.0};
    // std::atomic<double> motor_torques{0.0};
    int id_for_servo = 0;
    // 
    double max_effect_distance;
    double max_range;
    double initial_position = 0;
    double effects_relative_position;
    int loop_count = 1;
    
    int io_count = 0;
    #ifdef TIMED
    std::vector<float> hz_array;
    float std_val = 0.0;
    float std_error = 0.0;
    float std_sum_size = 50.0;
    #endif

    
    

    int missed_replies = 0;
    moteus_commands results;

    // motor data, can be put inside a struct most likely.
    double motor_position;
    double motor_torque;
    double motor_velocity;

    int motor_mode;
    int effect_number = 0;
    bool motor_stop = 0;
    bool zeroing;

    // Disable copy
    TorqueTuner(const TorqueTuner&) = delete;
    TorqueTuner& operator=(const TorqueTuner&) = delete;

    // Enable move
    TorqueTuner(TorqueTuner&&) noexcept = default;
    TorqueTuner& operator=(TorqueTuner&&) noexcept = default;

    // Input_Class * i;

    Haptic_Gestures_Library effect_lib;

    TorqueTuner(config_struct cfg, input_variables * ins, int id_value);
    
    void change_effect(int effect_list_index);

    moteus_commands update(moteus::Query::Result moteus_data);
    void stop_motor();
    std::string print_data();
    inline void send_position() { 
        //atomic_relative_motor_position.store(motor_position); 
    }
    inline void send_max_dist() { 
        //atomic_max_dist.store(0);
    }
    double map(double in_var, double range_data[4]);
    void set_effect(int effect_list_index);

};
