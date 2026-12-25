#include <lo/lo.h>
#include <lo/lo_cpp.h>
#include <cmath>
#include <cstdio>
#include <lo/lo_macros.h>
#include <lo/lo_serverthread.h>
#include <unistd.h>
#include <stdio.h>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <typeinfo>
#include <csignal>

#include "Haptic_Gestures.hpp"

#include "config.hpp"
// #include "servo_vector.hpp"
#include "key_input_class.hpp"


std::atomic<bool> keep_running(true);

double midi2frequency(int midi_note){
  return 440.0*std::pow(2,(midi_note-69.0)/12.0);
}

int main(int argc, char** argv) {
  
  double min_pw = -5.0f;
  double min_pw_spd = 0.0f;
  double max_pw = 5.0f;
  double min_angle = -1.0;
  double max_angle = 1.0;
  int min_mode = 0;
  int max_mode = 8;
  int trig_on = 1;
  int trig_off = 0;

 
  auto config = loadConfig("./config.txt");
  config_struct cf;
  cf.spring_slope = std::stof(config["springSlope"]);
  cf.spring_interpolator = std::stof(config["springInterpolator"]);
  cf.spring_strength = std::stof(config["springStrength"]);
  cf.click_m_d = std::stof(config["clickMaxDistance"]);
  cf.click_number_of_clicks = std::stof(config["numberofClicks"]);
  cf.click_strength = std::stof(config["clickStrength"]);
  cf.servo_number = std::stoi(config["servoNumber"]);
  cf.wall_strength = std::stoi(config["wallStrength"]);
  cf.spin_vel = std::stof(config["spinVel"]);
 
  
  int output_count = 0;
  /*
  set's up the moteus code to route the traffic to the pi3hat module 
  instead of over the canfd module. being wrapped in a ifdef allows 
  for it to prevent from being called when not compiling for pi3hat 
  */ 

  /*
  sets up the controller to in terms of what it is accepting for command inputs.
  other options are:
  moteus::kFloat;
  moteus::kIgnore;
  moteus::kIntxx; xx being different versions of int
  */ 
  
  // Multithreading section
  input_variables input_data;
 
  std::map<int, int> motor_id_bus = {{1,1},{2,2}};
  servo_vector * servos = new servo_vector(cf, &input_data, motor_id_bus);
  Input_Class * kbd = new Input_Class(servos);
  std::thread moteus_thread(&servo_vector::update, servos);
  std::thread input_thread(&Input_Class::run, kbd);
  
  std::unordered_map<int,std::vector<const double*>> ins;
  auto count = 0;
  for(const auto& cmd: servos->TT_list){
    ins.insert({count,{&cmd->motor_position,&cmd->motor_velocity,&cmd->motor_velocity}});
    count++;
  }
  
  
  int midi_value = 69;

  // TickData sine_data;
  std::chrono::high_resolution_clock::time_point prev_time, now;
  std::chrono::duration<double> time_dif;

  while(servos->running_process) {

    if (keep_running == false) {
      servos->running_process = false;
    }

    
    now = std::chrono::high_resolution_clock::now();
    time_dif += (now - prev_time);
    
    if(time_dif.count() >= 100.002){
      // linkit.print_ins();

      }
    if(time_dif.count() >= 0.0005){

      time_dif = std::chrono::seconds::zero();
    }
    
    prev_time = now;
  }
  // ends threading tasks
  moteus_thread.join();

  delete kbd;
  delete servos;
 
  exit(0);
}


