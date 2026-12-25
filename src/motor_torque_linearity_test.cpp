#include <cmath>
#include <cstdio>
#include <ostream>
#include <ratio>
#include <string>
#include <tuple>
#include <unistd.h>
#include <stdio.h>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <fstream>

#include <key_input_class.hpp>
#include <stdlib.h>
#include <stdio.h>

#include "moteus.h"
#include "Haptic_Gestures.hpp"
#include "Haptic_Gestures_Library.hpp"
#include "moteus_multiplex.h"
#include "moteus_protocol.h"

using namespace mjbots;

moteus::PositionMode::Command cmd;
moteus_commands results;

int missed_replies = 0;
bool process = 1;



auto send_recieve_moteus_data(moteus::Controller* controller, moteus::PositionMode::Command* command){
      const auto maybe_result = controller->SetPosition(*command);
      if(!maybe_result){
          missed_replies++;
          if(missed_replies > 3) {
            printf("\n\nMotor Timeout!\n");
            exit(0);
          }
        } else missed_replies = 0;

      const auto& result = *maybe_result;
      const auto& val = result.values;
      return val;
}


int main(int argc, char** argv){
  /*
  This test was used to examine the linearity of the system and asses if the haptic output is reliable and linear.
  */

  Input_Class * kbd = new Input_Class();
  
  std::thread input_thread(&Input_Class::run, kbd);

  std::ofstream MyFile("../test_data/lin_test_v2_held_with_quart_torque.txt");
  
  moteus::Controller::Options options;
    auto& pf = options.position_format;
    pf.position = moteus::kIgnore;
    pf.velocity = moteus::kIgnore;
    pf.feedforward_torque = moteus::kFloat;
    pf.kp_scale = moteus::kInt8;
    pf.kd_scale = moteus::kInt8;

  moteus::Controller c(options);
  c.SetStop();


  cmd.position = 0.0;
  cmd.velocity = 0.0;
  cmd.feedforward_torque = 0.0;
  cmd.kp_scale = 0.;
  cmd.kd_scale = 0.;
  double position = 0;
  double old_position = 0;
  double step = 0.02;

  std::chrono::high_resolution_clock::time_point prev_time, now;
  std::chrono::duration<double> time_dif;

  const auto& init_moteus_data = send_recieve_moteus_data(&c, &cmd);

  auto init_position = init_moteus_data.position;

  while(kbd->process.load()){
    now = std::chrono::high_resolution_clock::now();
    time_dif += (now-prev_time);

    ::usleep(10);
    // if (kbd->position_val.load() != position && !kbd->stream_bool.load()){
    //   MyFile << std::to_string(init_moteus_data.position)<< " | " << std::to_string(init_moteus_data.velocity) << " | "<< std::to_string(init_moteus_data.torque) << std::endl;
    //   position = kbd->position_val.load();
      
    //   std::cout << "New Position : " << cmd.position  << std::endl;
    // }

    if(kbd->stream_bool.load() && position < 0.25 && time_dif.count() >= .2){
      position += step;
    }

    cmd.feedforward_torque = position;
    // cmd.position = init_position;
    const auto& init_moteus_data = send_recieve_moteus_data(&c, &cmd);

    if(kbd->stream_bool.load() && time_dif.count() >= .2 && init_moteus_data.temperature < 65.0){
      MyFile << std::chrono::high_resolution_clock::to_time_t(now) << " " << std::to_string(position)<< " " << std::to_string(init_moteus_data.position)<< "  " << std::to_string(init_moteus_data.velocity) << "  "<< std::to_string(init_moteus_data.torque) << "  " << std::to_string(init_moteus_data.temperature)<< std::endl;
      std::cout <<  cmd.feedforward_torque << " " << init_moteus_data.torque << " " <<  init_moteus_data.temperature << std::endl;
      time_dif = std::chrono::seconds::zero();
    }
    prev_time = now;
  } 
  input_thread.join();
  c.SetStop();
  MyFile.close();
  return 0;
}