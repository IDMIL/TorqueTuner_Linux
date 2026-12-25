#include "Haptic_Gestures.hpp"
// #include "key_input_class.hpp"
#include "moteus_protocol.h"
#include <TorqueTuner.hpp>
#include <string>


using namespace mjbots;


TorqueTuner::TorqueTuner(config_struct cfg, input_variables * ins, int id_value): effect_lib{cfg, 0, 0, ins}{
      // i = kbd_c; //the address to the input class to observe the atomic variables contained inside of it
      // command values that affects the scalling of the position, velocity, and torque inputs into the PID
      id_for_servo = id_value;
      std::cout<<"id value:" <<id_for_servo<<std::endl;
      max_effect_distance = 0.1;
      //sends a stop command to ensure any remaining processes are finished on the controller

      //polls the motor to obtain an initial status of the device. Can be used for relative position of the effects or to move it back to the center.
      std::cout << "effect list size: " << effect_lib.get_effect_list_size() << " | number: " << effect_number << std::endl;
    }

void TorqueTuner::change_effect(int effect_list_index){ 
  effect_number += effect_list_index;
    
  if(effect_number < 0) effect_number = effect_lib.get_effect_list_size() - 1;
  if (effect_number >= effect_lib.get_effect_list_size()) effect_number = 0;
  std::cout << "Changing effect: " << effect_number << std::endl;
  effect_lib.change_effect(effect_number);
}

void TorqueTuner::set_effect(int eli){
  effect_number = eli;
  if(effect_number < 0) effect_number = effect_lib.get_effect_list_size()-1;
  if (effect_number >= effect_lib.get_effect_list_size()) effect_number = 0;
  std::cout << "setting effect: " << effect_number << std::endl;
  effect_lib.change_effect(eli);
}
moteus_commands TorqueTuner::update(moteus::Query::Result moteus_data){
 
  // // stops motor but does not cancel the process based on keyboard input.
  // if(i->effect_stop.load() != motor_stop){
  //   // if(i->effect_stop.load() == true) stop_motor();
  //   motor_stop = i->effect_stop.load();
  // }
  
  if(!motor_stop){
    // 1. reads data from the motor
    // 2. extracts the core data points
    motor_position = moteus_data.position; motor_torque = moteus_data.torque; motor_velocity = moteus_data.velocity;
    effects_relative_position = motor_position-initial_position;
    motor_mode = static_cast<int>(moteus_data.mode);
    // 5. calculates the next move of the effect.
    results = effect_lib.effect_calculation(effects_relative_position ,0,0);
    results.out_position = results.out_position + initial_position;
    // 4. stores the data points for OSC
    // motor_angle.store(effects_relative_position);

    // motor_torques.store(results.out_cv1);
    // std::cout <<"torque_val: " << motor_torques << std::endl;
    


  }

  io_count++;
  
  
  return results;
}

std::string TorqueTuner::print_data(){
  return "ID: " + std::to_string(id_for_servo) +
         " P: " + std::to_string(effects_relative_position) +
         " V: " + std::to_string(motor_velocity) +  
         " T: " + std::to_string(motor_torque) +
         " CMD Pos: " + std::to_string(results.out_position) +
         " CMD Vel: " + std::to_string(results.out_velocity) +
         " CMD T: " + std::to_string(results.out_torque);
}
  // fflush(stdout);
