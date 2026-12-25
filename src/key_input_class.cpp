#include <key_input_class.hpp>
#include <string>

Input_Class::Input_Class(servo_vector * sv): process{1}, effect_stop{0}, stream_bool{0}{
        servo_Vector = sv;
        effect_switch = {0,0,0,0};   
        printf("Input a command \n");
}

void Input_Class::run(){
    while(process){
        
    std::cin >> input_var;
    switch (input_var[0]) {
        // not sure what this is meant for yet, it is not used anywhere atm. I belive it was to manually set a position for the motor to move to...
        case 'p': //must be reworked to look into the required function
            std::cin>>input_float;
            position_val.store(input_float);
        break;
        case 'a': //must be reworked to look into the required function
            std::cin>>input_float;
            alpha_value.store(input_float);
        break;
        //stops the program
        case 'q':
            process = 0;
            servo_Vector->running_process = process;
        break;
        //stops effect but not the program
        case 'n':
            std::cout<<"stopping effect"<<std::endl;
            effect_stop.store(1);
        break;
        // starts the effect
        case 'y':
            std::cout<<"starting effect"<<std::endl;
            effect_stop.store(0);
        break;
        //cycles through the effect
        case '+':
            index = input_var[1] - '0';
            if(input_var.size() == 2 && index-1 < servo_Vector->TT_list.size() && index-1 >= 0){
                servo_Vector->change_servo_effect(1, (index-1));
                // servo_Vector->TT_list[index-1]->change_effect(1);
            }
        break;
        case '-':
            index = input_var[1] - '0';
            if(input_var.size() == 2 && index-1 < servo_Vector->TT_list.size() && index-1 >= 0){
                servo_Vector->change_servo_effect(-1, (index-1));
            }
        break;    
        // starts the streaming of the data
        case 's':
            if(input_var.size() == 2){
            switch (input_var[1]) {
                case 'y':
                std::cout<<"Starting Stream"<<std::endl;
                servo_Vector->print_data_stream = true;
                break;
                case 'n':
                std::cout<<"Ending Stream"<<std::endl;
                servo_Vector->print_data_stream = false;
                break;
                default:
                break;
                }
            }
        break;
        default:
        break;
        }
    }
}