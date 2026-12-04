#include <thread>
#include <iostream>
#include "display.hpp"
#include "bitmaps.hpp"
#include "message.hpp"
#include "broker.hpp"
#include "game_control.hpp"
#include "game_state.hpp"


static const int ballCenterPosX = 64;
static const int ballCenterPosY = 16;

GameControl::GameControl(Display& display) : display(&display) {
    gameState.ball_x = ballCenterPosX;
    gameState.ball_y = ballCenterPosY;
    gameState.score = 0;
    display.drawDisplay(gameState);
}

void GameControl::handleAccelerometer(const std::string& data) {
    const int speed = 8;
    double x, y, z;
    double hysteresis = 0.1;
    /*
     * TODO:
     * Decode the message data
     * Update gameState ball_x, ball_y according to accl values
     * Update gameState.score according to accl values
     * Draw display
     * Activity 5: publish 'boundary' message if ball out of screen
     */

    // Decode message data
    Message::decodeAccelerometerData(data, &x, &y, &z);
    // Update gameState ball_x, ball_y according to accl values
    
    // if y > hys* -> x--
    // if y < -hys* -> x++
    // if x > hys* -> y--
    // if x < -hys* -> y++
    // abs(x) < hys* -> no change
    // abs(y) < hys* -> no change


    // fix this!!!
    if (x > hysteresis) {
    gameState.ball_y -= speed;
    } 
    else if (x < -hysteresis) {
    gameState.ball_y += speed;
    }

    if (y > hysteresis) {
    gameState.ball_x -= speed;
    } 
    else if (y < -hysteresis) {
    gameState.ball_x += speed;
    }
    else {if (std::abs(x) < hysteresis && std::abs(y) < hysteresis) {
        // No change
    }
    else {
        // No change
    }

    }
   
    // Update gameState.score according to accl values
    gameState.score += (std::abs(x) + std::abs(y))*100;



    // check if ball is out of screen
    if (gameState.ball_x < 0 || gameState.ball_x > 127 || gameState.ball_y < 0 || gameState.ball_y > 31) {
        // publish 'boundary' message
        auto boundarymsg = std::make_unique<Message>("boundary", "1");
        Broker::getInstance().publish(std::move(boundarymsg));
    }
    else if (gameState.ball_x >= 0 && gameState.ball_x <= 127 && gameState.ball_y >= 0 && gameState.ball_y <= 31) {
        // publish 'boundary' message
        auto boundarymsg = std::make_unique<Message>("boundary", "0");
        Broker::getInstance().publish(std::move(boundarymsg));
    }
    // Draw Display
    display->drawDisplay(gameState);
}

void GameControl::handleButton(const std::string& data) {
    int gpio, value;

    Message::decodeButtonData(data, &gpio, &value);
    if (value == 0) 
    {
        std::cout << "RESET" << std::endl;
        gameState.ball_x = ballCenterPosX;
        gameState.ball_y = ballCenterPosY;
        gameState.score = 0;
        /*
         * TODO:
         * Center ball
         * Reset score
         */
    }
}

/*
* TODO:
* Create handler for 'boundary' messages
* Subtract score by 1000 if the data value is "1"
*/

void GameControl::handleBoundary(const std::string& data) {
    if (data == "1") {
        gameState.score -= 1000;
    }
    else if (data == "0") {
        // Do nothing
    }
    else {
        std::cerr << "Invalid boundary data: " << data << std::endl;
    }
}


void GameControl::onMessage(const Message& msg){
    // accelerometer message
    if (msg.topic.compare("accl") == 0) {
        handleAccelerometer(msg.data);
    }
    // button message
    else if (msg.topic.compare("btn") == 0) {
        handleButton(msg.data);
    }
    // boundary message
    else if (msg.topic.compare("boundary") == 0) {
        handleBoundary(msg.data);
    }
       
}