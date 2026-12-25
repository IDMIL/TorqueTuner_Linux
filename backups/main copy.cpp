// Copyright 2023 mjbots Robotic Systems, LLC.  info@mjbots.com
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

/// @file
///
/// Show how to send Position mode commands at a regular interval and
/// intepret telemetry data from the servo.

#include <cstdio>
#include <memory>
#include <unistd.h>
#include <stdio.h>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <atomic>

#include "moteus.h"
#include "moteus_multiplex.h"
#include "moteus_optional.h"
#include "moteus_protocol.h"

#include "RtWvOut.h"
#include "Envelope.h"
#include "Stk.h"
#include "SineWave.h"

using namespace mjbots;
using namespace stk;

std::atomic<bool> stream_bool = false;
std::atomic<bool> click = false;
bool old_click = false;
std::atomic<bool> process = true;
std::atomic<double> atomic_relative_motor_position = 0.0;
std::atomic<double> atomic_max_dist = 0.1;
StkFrames frames( 256, 1 );

// double last_val[7] = {0.0,0.0,0.0, 0.0, 0.0, 0.0, 0.0};
// int val_count = 0;

char escape_char;
int missed_replies = 0;
char input='A';
struct moteus_commands{
      double out_position;
      double out_torque;
};

//variables for calc
double relative_position;
double command_torque;

double command_position;
double latched_position;
double max_dist = 0.01; //add a list of distances to wrap over [0.1 0.2 0.02] or noise


class Input_Class{
  char input_var, input_val;
  public:
  Input_Class(){
    printf("Input a command \n");
  }
  void run(){
    while(process.load()){
      std::cin >> input_var;
      switch (input_var) {
        case 'q':
          process.store(0);
          break;
        case 's':
          std::cin >> input_val;
          switch (input_val) {
            case 'y':
              std::cout<<"Starting Stream"<<std::endl;
              stream_bool.store(1);
            break;
            case 'n':
              std::cout<<"Ending Stream"<<std::endl;
              stream_bool.store(0);
              break;
            default:
              break;
          }
          
      }
    }
  }
};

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

class Click{
  public:
    int status_count = 0;
    int kStatusPeriod = 10;
    double initial_position;
    double max_dist;
    double latched_position;
    double command_torque;
    double command_position;
    double relative_latched_position;
    moteus_commands m_out;
    Click() : initial_position{0}, latched_position{0}, max_dist{0.05}, m_out{0.0,0.0} {}

    void set_initial_position(double pos){
      initial_position = pos;
      latched_position = pos;
    }
    moteus_commands calculate(double pos){
      relative_position = initial_position-pos;

      // insert function here
      command_torque = std::fmod(relative_position,1);
      // command_torque = 0.0;
      // m_out.out_torque = command_torque;
      
      if(click.load()){
        click.store(false);
      }
      relative_latched_position = abs(pos-latched_position);
      atomic_relative_motor_position.store(relative_latched_position);

      if(relative_latched_position < max_dist) m_out.out_position = latched_position;
      else {
        latched_position = pos;
        click.store(true) ;
      }
      return m_out;
    }
};

class TorqueTuner {
  Click click_effect;
  public:
    int status_count = 0;
    int io_count = 0;
    moteus::Controller::Options options;
    moteus::Controller c;
    moteus::PositionMode::Command cmd;
    static constexpr int kStatusPeriod = 10;

    int missed_replies = 0;
    moteus_commands results;

    double motor_position;
    double motor_torque;
    double motor_velocity;

    TorqueTuner(){
      auto& pf = options.position_format;
      pf.position = moteus::kFloat;
      pf.velocity = moteus::kFloat;
      pf.feedforward_torque = moteus::kFloat;
      pf.kp_scale = moteus::kInt8;
      pf.kd_scale = moteus::kInt8;

      moteus::Controller c(options);

      c.SetStop();

      cmd.kp_scale = 1.5;
      cmd.kd_scale = 1.5;
      cmd.feedforward_torque = 0.0;

      const auto& init_moteus_data = send_recieve_moteus_data(&c, &cmd);
      click_effect.set_initial_position(init_moteus_data.position);
      send_max_dist();
    }
    

    void update(){
      while (process.load()) {
        ::usleep(10);
        const auto& moteus_data = send_recieve_moteus_data(&c, &cmd);
        motor_position = moteus_data.position; motor_torque = moteus_data.torque; motor_velocity = moteus_data.velocity;
        
        results = click_effect.calculate(moteus_data.position);

        cmd.position = results.out_position;
        cmd.feedforward_torque = results.out_torque;
        // send_position();
        

      io_count++;
      if(io_count > kStatusPeriod){
        send_max_dist();
      }
      if(stream_bool.load()){
        status_count++;
        if (status_count > kStatusPeriod) {
          status_count = 0;
          print_data();
        }
      }
      
        }
        ::usleep(10);
        stop_motor();
    }
    void stop_motor(){
      c.SetStop();
    }
    void print_data(){
      printf("Position: %6.3f  cmd_torque: %6.3f  vel: %6.3f  \r",
            motor_position,
            results.out_torque,
            motor_velocity);
      fflush(stdout);
    }
    void send_position() { atomic_relative_motor_position.store(motor_position); }
    void send_max_dist() { atomic_max_dist.store(click_effect.max_dist);}
};

auto send_recieve_moteus_data(moteus::Controller controller, moteus::PositionMode::Command command){
  const auto maybe_result = controller.SetPosition(command);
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

bool audio_loop(RtWvOut * dac, SineWave * sine){
  
  
    
  return 0;
}

int main(int argc, char** argv) {
  TorqueTuner tt;
  Input_Class kbd;
  std::thread moteus_thread(&TorqueTuner::update, tt);
  std::thread input_thread(&Input_Class::run, kbd);
  
    // Set the global sample rate before creating class instances.
  Stk::setSampleRate( 44100.0 );
  Stk::showWarnings( true );
 
  int nFrames = 100000;
  SineWave sine;
  Envelope envelope;
  RtWvOut *dac = 0;
 
  try {
    // Define and open the default realtime output device for one-channel playback
    dac = new RtWvOut( 1 );
    std::cout << dac->getFrameCount() << std::endl;
  }
  catch ( StkError & ) {
    exit( 1 );
  }
 
  sine.setFrequency( 441.0 );
 
  while(process.load()){
    try {
      // dac->tick( sine.tick( frames )  );
     }
    catch ( StkError & ) {
      return 1;
    }
  }
    
    
 
  

  moteus_thread.join();
  input_thread.join();
  delete dac;
  exit(0);
}
 
//  double const calc = roundf(atomic_relative_motor_position.load()/atomic_max_dist * 100.0)/100.0;
    
//     try {
//       double sum = 0;
//       for(int i=0 ; i < 7 ; i++){
//         sum = sum + last_val[i];
//       }
//       dac->tick( (sum +  std::min(1.000, calc)) / 8.0);
      
//       last_val[val_count] = calc;
//       val_count = (val_count + 1 )% 7;
//       printf("%f\r", sum);
//       // printf("%f, %f, %f, %f, %f, %f, %f\r", last_val[0], last_val[1], last_val[2], last_val[3], last_val[4], last_val[5], last_val[6]);
//      }
//     catch ( StkError & ) {
//       break;
//     }
//   }
