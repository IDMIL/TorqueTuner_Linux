#include "servo_vector.hpp"
#include "Haptic_Gestures.hpp"
#include <cstdio>
#include <iterator>
// #include <mapper/mapper_cpp.h>
#include <memory>
#include <string>

auto send_recieve_moteus_data_2(moteus::Controller* controller, moteus::PositionMode::Command* command, int replies, mjbots::moteus::Mode& error_code){
  /*
  Reads and recieves data from the moteus controller
  @param controller : moteus controller
  @param command : output command for the moteus controller. 
  Contain information target position, velocity, torque ammong other things.
  */
  if (error_code == moteus::Mode::kFault) {
    controller->SetStop();
  }
  
  const auto maybe_result = controller->SetPosition(*command);
  // take 3 tries and we exit the process.
  if(!maybe_result){
      replies++;
      if(replies > 3) {
        printf("\n\nMotor Timeout!\n");
        exit(0);
      }
    } else replies = 0;

  
  const auto& result = *maybe_result;
  const auto& val = result.values;
  
  return val;
}


servo_vector::servo_vector(config_struct cfg, input_variables * ins, std::map<int,int> servo_map)
:servo_number(cfg.servo_number){
  TT_list.reserve(servo_number);
  
  #ifdef pi3hat_var
  motor_id_bus = servo_map;
  tOptions.servo_map = motor_id_bus;
  _transport = std::make_shared<Transport>(tOptions);
  #endif
  for(int i = 0; i < servo_number ; i++) {
    std::string tt_name_formatted = "TT_" + std::to_string(i);
   
    missed_replies.push_back(0);
    error_codes.push_back(mjbots::moteus::Mode::kPosition);
    cmds.emplace_back();
    cmds[i].position = NaN;
    cmds[i].velocity = 0.0;

    const auto id = i+1;
    controllers.push_back(
        moteus::Controller(
            [&]() {
              moteus::Controller::Options options;
              #ifdef pi3hat_var
              options.transport = _transport;
              #endif
              options.id = id;
              options.bus = id;
              options.position_format.position = moteus::kFloat;
              options.position_format.velocity = moteus::kFloat;
              options.position_format.feedforward_torque = moteus::kFloat;
              options.position_format.kp_scale = moteus::kInt8;
              options.position_format.kd_scale = moteus::kInt8;
              return options;
            }()));
    
    TT_list.push_back(std::make_unique<TorqueTuner>(cfg, ins, id));
  }
  for (int i = 0; i < servo_number ; i++) {
    const auto& initial_response = 
    send_recieve_moteus_data_2(&controllers[i], &cmds[i], missed_replies[i], error_codes[i]);
    initial_positions.push_back(initial_response.position);
    controllers[i].SetStop();
    TT_list[i]->initial_position = initial_positions[i];
  } 
}
void servo_vector::change_servo_effect(int i, int servo_index){
  printf("%f\n",recieved_frames[servo_index].position);
  TT_list[servo_index]->initial_position = recieved_frames[servo_index].position;
  TT_list[servo_index]->change_effect(i);
}
void servo_vector::set_servo_effect(int i, int servo_index){
  TT_list[servo_index]->set_effect(i);
}
int servo_vector::get_active_effect_number(int servo_index){
  return TT_list[servo_index]->effect_number;
}
void servo_vector::update(){
  //will end the process if key-input q is triggered
  #ifdef TIMED
  constexpr double kStatusPeriodS = 0.1;
  double status_time = GetNow() + kStatusPeriodS;
  int hz_count = 0;
  #endif
  #ifdef TIMED
  hz_count++;
  #endif

  bool first_print = true;
  

  while(running_process){
    recieved_frames.clear();
    bool print_now = false;
    
    if(print_data_stream && ++status_count > kStatusPeriod){  
        status_count = 0;
        print_now = true;
      }
    
      
    for (int i = 0; i < servo_number ; i++){
      recieved_frames.push_back(send_recieve_moteus_data_2(&controllers[i], &cmds[i], missed_replies[i], error_codes[i]));
      error_codes[i] = recieved_frames[i].mode;
    }
      if(print_now){
        std::string out_string;
        if (!first_print) {
            out_string += "\033[" + std::to_string(servo_number) + "A";
        }
        first_print = false;

        // One line per servo: clear the line, write the data, newline
        for (int i = 0; i < servo_number; i++) {
            out_string += "\033[2K\r";
            out_string += TT_list[i]->print_data();
            out_string += '\n';
        }

        fputs(out_string.c_str(), stdout);
        fflush_unlocked(stdout);
      }
    
    for (int i = 0; i < servo_number ; i++){
      
      if (error_codes[i] == mjbots::moteus::Mode::kFault) {
        // if the motor is in fault mode, we set the initial position to the current position.
        TT_list[i]->initial_position = recieved_frames[i].position;
        printf("Motor %d in fault mode, exiting process.\n", i);
      }
      auto calc_result = TT_list[i].get()->update(recieved_frames[i]);
      cmds[i].position = calc_result.out_position;
      cmds[i].velocity = calc_result.out_velocity;
      cmds[i].feedforward_torque = calc_result.out_torque;
    }
    #ifdef TIMED
    const auto now_whole_process = GetNow();
    if (now_whole_process > status_time) {
      if (hz_array.size() == std_sum_size){
        for (const float& val : hz_array){
          std_val += val;
        }
        std_val = std_val/std_sum_size;
        for (const float& val : hz_array){
          std_error += std::pow((val-std_val),2);
        }
        std_error = std::sqrt(std_error/std_sum_size);
        printf("%3.3f ms Std,%3.3f ms error \n",
          std_val, std_error);
        std_val = 0;
        std_error = 0;
        hz_array = {};
      }
      // printf("%6.1f Hz \n",
      //   hz_count / kStatusPeriodS);
      hz_array.push_back(1/(hz_count / kStatusPeriodS)*1000);
      fflush(stdout);
      // printf("%i \n",hz_array.size());
      hz_count = 0;
      status_time += kStatusPeriodS;
    }
    #endif
    ::usleep(10);
  }
  for(auto c : controllers){
    c.SetStop();
  } 
}