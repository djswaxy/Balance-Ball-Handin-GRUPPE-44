#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <thread>
#include <iostream>
#include "broker.hpp"
#include "button.hpp"

Button::Button(std::string path_name, int gpio) : gpio(gpio)
{
    /*
     * TODO: 
     TODOS DONE!
     * Request GPIO Inputs
     * - Open gpio device
     */

    

    // Open the gpio device
    fd = open(path_name.c_str(), O_RDONLY);
    // error handling
    if (fd < 0)
    {
        std::cerr << "Failed to open gpio device" << std::endl;
        return;
    }

    isActive = true;
}

Button::~Button()
{
    isActive = false;
    /*
    DONE
     * Close File descriptors
     */
    close(fd);
}

void Button::ButtonThread()
{
    while (isActive)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        /*
        TODOS DONE!
         * TODO:
         * Read value from button device node (Posix)
         * Encode value to message data string
         * Create a message
         * Publish the message
         */

        char buf[16]; // buffer where read data will be stored
        ssize_t bytes_read = read(fd, buf, sizeof(buf) - 1); // space for zero termination

        // error handling
        if (bytes_read <= 0)
        {
            std::cerr << "Failed to read button state" << std::endl;
            return;
        }
        buf[bytes_read] = '\0'; // add zero termination to the string

        int value = std::atoi(buf); // convert string to integer

        // encode to string with function from message.hpp will have gpio num and value of the gpio btn 
        std::string encodedButtonData = Message::encodeButtonData(gpio, value); 
        
        // make message with topic button topic is btn
        auto message = std::make_unique<Message>("btn", encodedButtonData);

        // publish the message
        // get  instance of broker and publish the message
        Broker::getInstance().publish(std::move(message));


    }
}
