#include "led.hpp"
#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <functional>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <queue>
#include <memory>
#include <chrono>
#include "broker.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#include "button.hpp"

Led::Led(std::string path_name)
{
    /*
     * TODO: 
     TODOS DONE!
     * Request GPIO Inputs
     * - Open gpio device
     */

    

    // Open the gpio device
    fd = open(path_name.c_str(), O_WRONLY);
    // error handling
    if (fd < 0)
    {
        std::cerr << "Failed to open gpio device" << std::endl;
        return;
    }

    //isActive = true;
}

Led::~Led()
{
    //isActive = false;
    /*
    DONE
     * Close File descriptors
     */
    close(fd);
}

void Led::on(){
    write(fd, "1", 1);
}

void Led::off() {
    write(fd, "0", 1);
}

void Led::onMessage(const Message &msg)
{
    if (msg.topic.compare("boundary") == 0) {
        if (msg.data == "1") {
            on();
        } else if (msg.data == "0") {
            off();
        }
    }
}