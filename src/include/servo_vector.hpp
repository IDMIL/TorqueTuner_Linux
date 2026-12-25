
// #include <key_input_class.hpp>
#include <map>
#include <vector>

#include "moteus_protocol.h"
#include "moteus.h"
#include "moteus_multiplex.h"
#include "moteus_protocol.h"

#include "TorqueTuner.hpp"


#ifdef pi3hat_var
#include "pi3hat_moteus_transport.h"
using Transport = mjbots::pi3hat::Pi3HatMoteusTransport;
#endif


class servo_vector{
  private:
  int servo_number;
  int status_count = 0;
  int kStatusPeriod = 10;
  std::vector<moteus::Query::Result> send_frames;
  
  std::vector<mjbots::moteus::Controller> controllers;
  std::vector<double> initial_positions;
  std::vector<int> missed_replies;
  std::vector<mjbots::moteus::Mode> error_codes;
  
  
  #ifdef pi3hat_var
  Transport::Options tOptions;
  std::map<int, int> motor_id_bus;
  std::shared_ptr<Transport> _transport;
  #endif
  // Input_Class * kbd;

  public:
  void change_servo_effect(int i, int servo_index);
  void set_servo_effect(int ei, int servo_index);
  int get_active_effect_number(int servo_index);
  std::vector<moteus::Query::Result> recieved_frames;
  bool running_process = true;
  bool print_data_stream = false;
  std::vector<moteus::PositionMode::Command> cmds;
  servo_vector(config_struct cfg, input_variables * ins, std::map<int,int> servo_map);
  void update();
  std::vector<std::unique_ptr<TorqueTuner>> TT_list;
};