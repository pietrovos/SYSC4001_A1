/**
 *
 * @file interrupts.cpp
 * @author Sasisekhar Govind
 * @author Pietro Adamvoski
 *
 */

#include<interrupts.hpp>

int main(int argc, char** argv) {

    //vectors is a C++ std::vector of strings that contain the address of the ISR
    //delays  is a C++ std::vector of ints that contain the delays of each device
    //the index of these elemens is the device number, starting from 0
    auto [vectors, delays] = parse_args(argc, argv);
    std::ifstream input_file(argv[1]);

    std::string trace;      //!< string to store single line of trace file
    std::string execution;  //!< string to accumulate the execution output

    /******************ADD YOUR VARIABLES HERE*************************/
    int total_time = 0;
    const int save_context_duration = 10;
    /******************************************************************/

    //parse each line of the input trace file
    while(std::getline(input_file, trace)) {
        auto [activity, duration_intr] = parse_trace(trace);

        /******************ADD YOUR SIMULATION CODE HERE*************************/
        
        if (activity == "CPU") {
            //CPU burst
            execution += std::to_string(total_time) + ", " + std::to_string(duration_intr) + ", CPU Burst\n";
            total_time += duration_intr;
        } 
        
        else if (activity == "SYSCALL" || activity == "END_IO") {
            int device_number = duration_intr;
            int device_delay_time = delays.at(device_number);

            //1. Switch to kernel mode
            execution += std::to_string(total_time) + ", 1, switch to kernel mode\n";
            total_time += 1;

            //2. Save context
            execution += std::to_string(total_time) + ", " + std::to_string(save_context_duration) + ", context saved\n";
            total_time += save_context_duration;

            //3. Find vector in memory
            char vector_address[10];
            sprintf(vector_address, "0x%04X", (ADDR_BASE + (device_number * VECTOR_SIZE)));
            std::string vector_address_string(vector_address);
            execution += std::to_string(total_time) + ", 1, find vector " + std::to_string(device_number) + " in memory position " + vector_address_string + "\n";
            total_time += 1;

            //4. Load address into PC
            execution += std::to_string(total_time) + ", 1, load address " + vectors.at(device_number) + " into the PC\n";
            total_time += 1;

            
            //run the ISR 
            std::string isr_desc = (activity == "SYSCALL") ? "SYSCALL: run the ISR (device driver)" : "ENDIO: run the ISR (device driver)";
            execution += std::to_string(total_time) + ", 40, " + isr_desc + "\n";
            total_time += 40;

            //transfer data from device to memory 
            if (activity == "SYSCALL") {
                execution += std::to_string(total_time) + ", 40, transfer data from device to memory\n";
                total_time += 40;
            }

            //Check for errors or check device status 
            int used = 40;
            if (activity == "SYSCALL") used += 40;
            int remaining = device_delay_time - used;
            std::string last_desc = (activity == "SYSCALL") ? "check for errors" : "check device status";
            execution += std::to_string(total_time) + ", " + std::to_string(remaining) + ", " + last_desc + "\n";
            total_time += remaining;
            
        }

        else {
            throw std::domain_error("each operation must be one of CPU, END_IO or SYSCALL\n");
        }
        /************************************************************************/
    }

    input_file.close();

    write_output(execution);

    return 0;
}