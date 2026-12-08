#pragma once

#include "CControlPi.h"
#include <thread>
//#include "opencv4/opencv2/cvconfig.h"

/**
*
* @brief Base class for basic C++ game design
*
* This class acts as a parent "Template" for simple C++ games
*
* @author Derek Wilson
*/
class CBase4618
{
protected:
    CControlPi _control;   ///< CControl object for microcontroller interface
    cv::Mat _canvas;   ///< opencv mat object to draw on

    /**
    *
    * @brief Pure virtual method for video game gpio
    *
    *
    * @return void
    *
    */
    virtual void gpio() = 0;

    /**
    *
    * @brief Pure virtual method for video game update
    *
    *
    * @return void
    *
    */
    virtual void update() = 0;

    /**
    *
    * @brief Pure virtual method for video game draw
    *
    *
    * @return void
    *
    */
    virtual void draw() = 0;

public:

    /**
    *
    * @brief CBase4618 Constructor
    *
    *
    * @return void
    *
    */
    CBase4618();

    /**
    *
    * @brief CBase4618 Deconstructor
    *
    *
    * @return void
    *
    */
    ~CBase4618();

    /**
    *
    * @brief Pure virtual method for game run
    *
    *
    * @return void
    *
    */
    virtual void run() = 0;
};

