#include "CRecyclingSort.h"

#define CVUI_DISABLE_COMPILATION_NOTICES
#define CVUI_IMPLEMENTATION

#include "cvui.h"
#include <unistd.h>

#define FRAME_W 320
#define FRAME_H 240
#define MENU_NAME "MENU"
#define HSV_MAX 255
#define HSV_MIN 0
#define H_THRESH 20
#define TRACK_LEN 275
#define SERVO1 2
#define SERVO2 3
#define SERVO3 4
#define MOTOR 17
#define SERVO_INIT 5
#define SERVO_FULL SERVO_INIT + 45
#define SERVO_DELAY_S 0.5
#define MOTOR_DELAY_S 1
#define YW_BUTT 11
#define GR_BUTT 13
#define OR_BUTT 19
#define BL_BUTT 26
#define MAN_BUTT 12
#define START_BUTT 16
#define BUTTON_HEIGHT 75
#define SORT_TIMING 1.75
#define YELLOW_OFFSET 5
#define MANUAL_TIMING 1
#define YW_LED 21
#define GR_LED 20
#define OR_LED 22
#define BL_LED 27
#define START_LED 24
#define MAN_LED 23
#define ORANGE_BIN "S 1 0 \n"
#define GREEN_BIN "S 1 1 \n"
#define YELLOW_BIN "S 1 2 \n"
#define BLUE_BIN "S 1 3 \n"
#define TURN_ON "S 0 1 \n"
#define MANUAL_MODE "S 0 2 \n"

enum ball_colour
{
    ORANGE,
    GREEN,
    YELLOW,
    BLUE,
    NO_BALL,
};

CRecyclingSort::CRecyclingSort()
{
    cvui::init(MENU_NAME);

    _cam.open("libcamerasrc ! videoconvert ! appsink", cv::CAP_GSTREAMER);
    _cam.set(cv::CAP_PROP_FRAME_WIDTH, FRAME_W);
    _cam.set(cv::CAP_PROP_FRAME_HEIGHT, FRAME_H);

    if (_cam.isOpened() == false)
    {
        std::cout << "\nCAMERA FAILED TO OPEN\n" << std::endl;
        _exit_cond = true;
    }

    _cam_mask = cv::imread("cam_mask.png");

    //flags
    _raw_img_f = false;
    _exit_cond = false;
    _ball_colour = NO_BALL;
    _orange_flag = false;
    _green_flag = false;
    _yellow_flag = false;
    _blue_flag = false;
    _no_ball_flag = false;
    _last_ball_colour = NO_BALL;
    _button_trigger = false;

    //button flags
    _orange_button = false;
    _green_button = false;
    _yellow_button = false;
    _blue_button = false;
    _last_orange_button = false;
    _last_green_button = false;
    _last_yellow_button = false;
    _last_blue_button = false;
    _last_start_button = false;
    _start = false;

    //manual mode
    _manual_mode = false;
    _man_sort_or = false;
    _man_sort_gr = false;
    _man_sort_yw = false;
    _man_sort_bl = false;

    //timing
    _tick_frequency = cv::getTickFrequency();

    //hsv colour values
    _orange_h_min = 0;
    _orange_h_max = 10;
    _blue_h_min = 85;
    _blue_h_max = 130;
    _green_h_min = 36;
    _green_h_max = 70;
    _yellow_h_min = 28;
    _yellow_h_max = 41;
    _s_min = 100;
    _s_max = 255;
    _v_min = 20;
    _v_max = 255;

    reset_counter();
    servo_init();
}

CRecyclingSort::~CRecyclingSort()
{
    servo_init();
    _server.stop();
}

void CRecyclingSort::gpio()
{
//get button to switch into manual mode
    bool manual_button = _com.get_button(MAN_BUTT);
    _start_button = _com.get_button(START_BUTT);

    _orange_button += _com.get_button(OR_BUTT);
    _green_button += _com.get_button(GR_BUTT);
    _yellow_button += _com.get_button(YW_BUTT);
    _blue_button += _com.get_button(BL_BUTT);

    _server.get_cmd(_command);

    if(_command.size() > 0)
    {
    for (int i = 0; i < _command.size(); i++)
        {
        std::string command = _command.at(i);

        std::cout << command;

        if (command == "S 1 0 \n")
            {
            _orange_button = true;
            }
        else if (command == "S 1 1 \n")
            {
            _green_button = true;
            }
        else if (command == "S 1 2 \n")
            {
            _yellow_button = true;
            }
        else if (command == "S 1 3 \n")
            {
            _blue_button = true;
            }
        else if (command == TURN_ON)
            {
            _start_button = true;
            }
        else if (command == MANUAL_MODE)
            {
            _manual_mode = true;
            }
        }
    }

    if (manual_button == true && _last_manual_button == false && _manual_mode == false)
        _manual_mode = true;
    else if (manual_button == true && _last_manual_button == false && _manual_mode == true)
        _manual_mode = false;

    if (_start_button == true && _last_start_button == false && _start == false)
        _start = true;
    else if (_start_button == true && _last_start_button == false && _start == true)
        _start = false;

    _last_manual_button = manual_button;
    _last_start_button = _start_button;

    if (_start)
        _com.set_data(DIGITAL, START_LED, 1);
    else
        _com.set_data(DIGITAL, START_LED, 0);

    if(_manual_mode)
        _com.set_data(DIGITAL, MAN_LED,1);
    else
        _com.set_data(DIGITAL, MAN_LED, 0);
}

void CRecyclingSort::update()
{
    _orange_sort = cv::Mat::zeros(FRAME_W, FRAME_H, CV_8UC1);
    _raw = raw_cam();

    cv::Mat mask;

    cv::cvtColor(_raw, _hsv, cv::COLOR_BGR2HSV);    //convert color
    cv::cvtColor(_cam_mask, mask, cv::COLOR_BGR2GRAY);
    cv::split(_hsv, _hsv_ch);

    cv::Scalar orange_min = cv::Scalar(_orange_h_min, _s_min, _v_min);
    cv::Scalar orange_max = cv::Scalar(_orange_h_max, _s_max, _v_max);

    cv::Scalar blue_min = cv::Scalar(_blue_h_min, _s_min, _v_min);
    cv::Scalar blue_max = cv::Scalar(_blue_h_max, _s_max, _v_max);

    cv::Scalar green_min = cv::Scalar(_green_h_min, _s_min, _v_min);
    cv::Scalar green_max = cv::Scalar(_green_h_max, _s_max, _v_max);

    cv::Scalar yellow_min = cv::Scalar(_yellow_h_min, _s_min, _v_min);
    cv::Scalar yellow_max = cv::Scalar(_yellow_h_max, _s_max, _v_max);

    cv::inRange(_hsv, orange_min, orange_max, _orange_sort); //orange color detect
    cv::inRange(_hsv, blue_min, blue_max, _blue_sort);  //blue color detect
    cv::inRange(_hsv, green_min, green_max, _green_sort);   //green color detect
    cv::inRange(_hsv, yellow_min, yellow_max, _yellow_sort);   //yellow color detect

    cv::Scalar mean_val_or = cv::mean(_orange_sort, mask);
    cv::Scalar mean_val_bl = cv::mean(_blue_sort, mask);
    cv::Scalar mean_val_gr = cv::mean(_green_sort, mask);
    cv::Scalar mean_val_yw = cv::mean(_yellow_sort, mask);

    cv::imshow("mean green", mean_val_gr);

    if(_start && !_manual_mode && mean_val_or[0] > H_THRESH && mean_val_or[0] > mean_val_bl[0] && mean_val_or[0] > mean_val_yw[0] && mean_val_or[0] > mean_val_gr[0])
    {
        std::cout << "\nORANGE: BIN1";
        _ball_colour = ORANGE;
    }
    else if (_start && !_manual_mode && mean_val_bl[0] > H_THRESH && mean_val_bl[0] > mean_val_or[0] && mean_val_bl[0] > mean_val_yw[0] && mean_val_bl[0] > mean_val_gr[0])
    {
        std::cout << "\nBLUE: BIN3";
        _ball_colour = BLUE;
    }
    else if (_start && !_manual_mode && mean_val_gr[0] > H_THRESH && mean_val_gr[0] > mean_val_or[0] && mean_val_gr[0] > mean_val_yw[0] && mean_val_gr[0] > mean_val_bl[0])
    {
        std::cout << "\nGREEN: BIN4";
        _ball_colour = GREEN;
    }
    else if (_start && !_manual_mode && mean_val_yw[0] > H_THRESH && mean_val_yw[0] > mean_val_or[0] && mean_val_yw[0] > mean_val_gr[0] && mean_val_yw[0] > mean_val_bl[0])
    {
        std::cout << "\nYELLOW: BIN2";
        _ball_colour = YELLOW;
    }
    else if (_start && !_manual_mode)
    {
        std::cout << "\nNO BALL";
        _ball_colour = NO_BALL;
    }

    //proper timing

    if (_start && _manual_mode == true)  //manual mode
    {
        bool orange_button;
        bool green_button;
        bool yellow_button;
        bool blue_button;

        if (!_button_trigger)    //dont update button while system is running
        {
            //get buttons

            _button_trigger = _orange_button || _green_button || _yellow_button || _blue_button;

            if (_orange_button == true)
            {
                _ball_colour = ORANGE;
            }
            else if (_green_button == true)
            {
                _ball_colour = GREEN;
            }
            else if (_yellow_button == true)
            {
                _ball_colour = YELLOW;
            }
            else if (_blue_button == true)
            {
                _ball_colour = BLUE;
            }
            else
                _ball_colour = NO_BALL;

        }

        //_last_orange_button = orange_button;
        //_last_green_button = green_button;
        //_last_yellow_button = yellow_button;
        //_last_blue_button = blue_button;

        if (_manual_mode && _button_trigger)
        {

            std::cout << "manual sort";

            manual_sort(_ball_colour);

            _orange_button = false;
            _green_button = false;
            _yellow_button = false;
            _blue_button = false;
            _button_trigger = false;
        }

        if ((_ball_colour != _last_ball_colour) && _start_ball_timer == false)
        {
            _ball_timing_start = cv::getTickCount();
            _start_ball_timer = true;
        }

        double current_tick = cv::getTickCount(); //get current time

        if(_start && !((current_tick - _ball_timing_start) / _tick_frequency >= SORT_TIMING)) //only update new colour after time
        {
            if (!_manual_mode)
            {
                _ball_colour = _last_ball_colour;
            }
        }
    }
    else
    {
        _start_ball_timer = false;
    }

    if (_start && !_manual_mode)
    {
        sort_ball(_ball_colour);
    }

    _last_ball_colour = _ball_colour;

}

void CRecyclingSort::draw()
{
    _canvas = cv::Mat::zeros(800,800, CV_8UC3);
    int but_sep_w = 120;
    int track_sep_h = 60;
    cv::Point track_pos = cv::Point(50,50);

    //trackbars
    cvui::text(_canvas, track_pos.x, track_pos.y, "ORANGE MAX H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_orange_h_max, HSV_MIN, HSV_MAX);
    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "ORANGE MIN H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_orange_h_min, HSV_MIN, HSV_MAX);

    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "YELLOW MAX H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_yellow_h_max, HSV_MIN, HSV_MAX);
    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "YELLOW MIN H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_yellow_h_min, HSV_MIN, HSV_MAX);

    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "BLUE MAX H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_blue_h_max, HSV_MIN, HSV_MAX);
    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "BLUE MIN H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_blue_h_min, HSV_MIN, HSV_MAX);

    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "GREEN MAX H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_green_h_max, HSV_MIN, HSV_MAX);
    track_pos += cv::Point(-but_sep_w, track_sep_h);
    cvui::text(_canvas, track_pos.x, track_pos.y, "GREEN MIN H");
    track_pos += cv::Point(but_sep_w, 0);
    cvui::trackbar(_canvas, track_pos.x, track_pos.y, TRACK_LEN, &_green_h_min, HSV_MIN, HSV_MAX);

    //buttons
    cv::Point button_pos = cv::Point(500, 50);
    cv::Point text_pos = button_pos + cv::Point(150,0);

    bool manual_button = cvui::button(_canvas, button_pos.x, button_pos.y, "MANUAL MODE");
    bool start_button = cvui::button(_canvas, text_pos.x, text_pos.y, "START/STOP");

    text_pos += cv::Point(0, BUTTON_HEIGHT);
    cvui::text(_canvas, text_pos.x, text_pos.y, "ORANGE: " + std::to_string(_orange));

    cv::Scalar rect_colour;
    if (_start == true)
        rect_colour = cv::Scalar(0,255,0);
    else
        rect_colour = cv::Scalar(0,0,255);


    ///cvui::rectangle(_canvas, cv::Point(500,25), cv::Point(500,50),rect_colour, -1);


    if (manual_button == true && _last_manual_button == false && _manual_mode == false)
    {
        _manual_mode = true;
    }
    else if (manual_button == true && _last_manual_button == false && _manual_mode == true)
    {
        _manual_mode = false;
    }
    if (start_button == true && _last_start_button == false && _start == false)
    {
        _start = true;
    }
    else if (start_button == true && _last_start_button == false && _start== true)
    {
        _start = false;
    }


    if (_manual_mode)
    {
        button_pos += cv::Point(0, BUTTON_HEIGHT);
        _orange_button += cvui::button(_canvas, button_pos.x, button_pos.y, "ORANGE");

        button_pos += cv::Point(0, BUTTON_HEIGHT);
        _green_button += cvui::button(_canvas, button_pos.x, button_pos.y, "GREEN");

        button_pos += cv::Point(0, BUTTON_HEIGHT);
        _yellow_button += cvui::button(_canvas, button_pos.x, button_pos.y, "YELLOW");

        button_pos += cv::Point(0, BUTTON_HEIGHT);
        _blue_button += cvui::button(_canvas, button_pos.x, button_pos.y, "BLUE");
    }

    _last_manual_button += manual_button;

    //display windows
    cv::imshow("RAW CAM", _raw);
    cv::imshow("ORANGE", _orange_sort);
    cv::imshow("BLUE", _blue_sort);
    cv::imshow("GREEN", _green_sort);
    cv::imshow("YELLOW", _yellow_sort);

    cvui::update();

    cv::imshow(MENU_NAME, _canvas);

    cv::Point win_pos = cv::Point(20,20);

    //position windows
    cv::moveWindow("RAW CAM", win_pos.x,win_pos.y);
    win_pos += cv::Point(FRAME_W, 0);
    cv::moveWindow("ORANGE", win_pos.x,win_pos.y);
    win_pos += cv::Point(FRAME_W, 0);
    cv::moveWindow("YELLOW", win_pos.x,win_pos.y);
    win_pos += cv::Point(FRAME_W, 0);
    cv::moveWindow(MENU_NAME, win_pos.x, win_pos.y);
    win_pos += cv::Point(-FRAME_W, FRAME_H);
    cv::moveWindow("BLUE", win_pos.x, win_pos.y);
    win_pos += cv::Point(-FRAME_W, 0);
    cv::moveWindow("GREEN", win_pos.x, win_pos.y);
    win_pos += cv::Point(-FRAME_W, 0);


    int key = cv::waitKey(5);


    if (key == 'q' || key =='Q')
        _exit_cond = true;
}

cv::Mat CRecyclingSort::raw_cam()
{

    cv::Mat img;
    _cam >> img;

    if (img.empty() == false)
    {
        _raw_img_f = true;
    }
    else
    {
        std::cout << "\nIMAGE IS EMPTY\n";
        _raw_img_f = false;
        return cv::Mat::zeros(100,100, CV_8UC3);
    }

    return img;
}
void CRecyclingSort::run()
{
    std::thread t(&CRecyclingSort::network_thread, &_server);
    t.detach();

    do
    {
        gpio();
        update();
        draw();
    }
    while(_exit_cond == false);

    _server.stop();
}

void CRecyclingSort::sort_ball(int colour)
{
    switch (colour)
    {
    case(ORANGE):
    {
        _already_init = false;
        if (_orange_flag == false)  //only start timer once
        {
            _orange_start = cv::getTickCount();
            _orange_flag = true;
        }
        double current_tick = cv::getTickCount(); //get current time

        if((current_tick - _orange_start) / _tick_frequency >= SERVO_DELAY_S)
        {
            //set other servos to 0
            _com.set_data(SERVO, SERVO2, SERVO_INIT);
            _com.set_data(SERVO, SERVO3, SERVO_INIT);

            _com.set_data(SERVO, SERVO1, SERVO_FULL); //move servo
            _com.set_data(DIGITAL, MOTOR, 1);
            _orange_flag = false;

            turn_led(ORANGE);
        }

        _no_ball_start = cv::getTickCount();    //reset the stop motor counter
        break;
    }
    case(YELLOW):
    {
        _already_init = false;
        if (_yellow_flag == false)  //only start timer once
        {
            _yellow_start = cv::getTickCount();
            _yellow_flag = true;
        }
        double current_tick = cv::getTickCount(); //get current time

        if((current_tick - _yellow_start) / _tick_frequency >= SERVO_DELAY_S)
        {
            //set other servos to 0

            _com.set_data(SERVO, SERVO2, SERVO_FULL - YELLOW_OFFSET); //move servo

            _com.set_data(SERVO, SERVO1, SERVO_INIT);
            _com.set_data(SERVO, SERVO3, SERVO_INIT);

            _com.set_data(DIGITAL, MOTOR, 1);
            _yellow_flag = false;
            turn_led(YELLOW);
        }

        _no_ball_start = cv::getTickCount();    //reset the stop motor counter
        break;
    }
    case(BLUE):
    {
        _already_init = false;
        if (_blue_flag == false)  //only start timer once
        {
            _blue_start = cv::getTickCount();
            _blue_flag = true;
        }
        double current_tick = cv::getTickCount(); //get current time

        if((current_tick - _blue_start) / _tick_frequency >= SERVO_DELAY_S)
        {
            //set other servos to 0
            _com.set_data(SERVO, SERVO1, SERVO_INIT);
            _com.set_data(SERVO, SERVO2, SERVO_INIT);

            _com.set_data(SERVO, SERVO3, SERVO_FULL); //move servo
            _com.set_data(DIGITAL, MOTOR, 1);
            _blue_flag = false;
            turn_led(BLUE);
        }

        _no_ball_start = cv::getTickCount();    //reset the stop motor counter
        break;
    }
    case(GREEN):
    {
        _already_init = false;
        if (_green_flag == false)  //only start timer once
        {
            _green_start = cv::getTickCount();
            _green_flag = true;
        }
        double current_tick = cv::getTickCount(); //get current time

        if((current_tick - _green_start) / _tick_frequency >= SERVO_DELAY_S)
        {
            //set all servos to 0
            _com.set_data(SERVO, SERVO1, SERVO_INIT);
            _com.set_data(SERVO, SERVO2, SERVO_INIT);
            _com.set_data(SERVO, SERVO3, SERVO_INIT);

            _com.set_data(DIGITAL, MOTOR, 1);
            _green_flag = false;
            turn_led(GREEN);
        }

        _no_ball_start = cv::getTickCount();    //reset the stop motor counter
        break;
    }
    case(NO_BALL):
    {
        turn_led(NO_BALL);

        double current_tick = cv::getTickCount(); //get current time

        if((current_tick - _no_ball_start) / _tick_frequency >= MOTOR_DELAY_S)
        {
            if (!_already_init)
                servo_init();
            _no_ball_flag = false;
        }
        break;
    }
    }
}

void CRecyclingSort::servo_init()
{
    _com.set_data(DIGITAL, MOTOR, 0);
    if (_manual_mode)
    {
        user_sleep(0.25);
    }
    _com.set_data(SERVO, SERVO1,SERVO_INIT);
    _com.set_data(SERVO, SERVO2,SERVO_INIT);
    _com.set_data(SERVO, SERVO3,SERVO_INIT);

    turn_led(NO_BALL);

    _already_init = true;
}

void CRecyclingSort::manual_sort(int colour)
{
    switch (colour)
    {
    case(ORANGE):
    {
        //LED's
        turn_led(ORANGE);

        //servos
        _com.set_data(SERVO, SERVO2, SERVO_INIT);
        _com.set_data(SERVO, SERVO3, SERVO_INIT);

        _com.set_data(SERVO, SERVO1, SERVO_FULL); //move servo
        _com.set_data(DIGITAL, MOTOR, 1);

        user_sleep(MANUAL_TIMING);

        servo_init();
        _orange++;

        break;
    }
    case(YELLOW):
    {
        //LED's
        turn_led(YELLOW);

        _com.set_data(SERVO, SERVO1, SERVO_INIT);
        _com.set_data(SERVO, SERVO3, SERVO_INIT);

        _com.set_data(SERVO, SERVO2, SERVO_FULL - YELLOW_OFFSET); //move servo
        _com.set_data(DIGITAL, MOTOR, 1);

        user_sleep(MANUAL_TIMING);

        servo_init();
        _yellow++;
        break;
    }
    case(BLUE):
    {
        //LED's
        turn_led(BLUE);

        _com.set_data(SERVO, SERVO1, SERVO_INIT);
        _com.set_data(SERVO, SERVO2, SERVO_INIT);

        _com.set_data(SERVO, SERVO3, SERVO_FULL); //move servo
        _com.set_data(DIGITAL, MOTOR, 1);

        user_sleep(MANUAL_TIMING);

        servo_init();
        _blue++;
        break;
    }
    case(GREEN):
    {
        //LED's
        turn_led(GREEN);

        _com.set_data(SERVO, SERVO1, SERVO_INIT);
        _com.set_data(SERVO, SERVO2, SERVO_INIT);
        _com.set_data(SERVO, SERVO3, SERVO_INIT); //move servo
        _com.set_data(DIGITAL, MOTOR, 1);

        user_sleep(MANUAL_TIMING);

        servo_init();
        _green++;
        break;
    }
    case(NO_BALL):
    {
        servo_init();
        turn_led(NO_BALL);
    }
    }
}

void CRecyclingSort::user_sleep(double time)
{

    _sleep_start = cv::getTickCount();

    double current_tick = cv::getTickCount(); //get current time

    while((current_tick - _sleep_start) / _tick_frequency <= time)
    {
        current_tick = cv::getTickCount();
    }

}

void CRecyclingSort::reset_counter()
{
    _orange = 0;
    _green = 0;
    _blue = 0;
    _yellow = 0;
}

void CRecyclingSort::turn_led(int colour)
{
    switch (colour)
    {
    case(ORANGE):

        _com.set_data(DIGITAL, OR_LED, 1);
        _com.set_data(DIGITAL, GR_LED, 0);
        _com.set_data(DIGITAL, BL_LED, 0);
        _com.set_data(DIGITAL, YW_LED, 0);
        break;

    case(GREEN):

        _com.set_data(DIGITAL, OR_LED, 0);
        _com.set_data(DIGITAL, GR_LED, 1);
        _com.set_data(DIGITAL, BL_LED, 0);
        _com.set_data(DIGITAL, YW_LED, 0);
        break;

    case(YELLOW):

        _com.set_data(DIGITAL, OR_LED, 0);
        _com.set_data(DIGITAL, GR_LED, 0);
        _com.set_data(DIGITAL, BL_LED, 0);
        _com.set_data(DIGITAL, YW_LED, 1);
        break;

    case(BLUE):

        _com.set_data(DIGITAL, OR_LED, 0);
        _com.set_data(DIGITAL, GR_LED, 0);
        _com.set_data(DIGITAL, BL_LED, 1);
        _com.set_data(DIGITAL, YW_LED, 0);
        break;

    case(NO_BALL):

        _com.set_data(DIGITAL, OR_LED, 0);
        _com.set_data(DIGITAL, GR_LED, 0);
        _com.set_data(DIGITAL, BL_LED, 0);
        _com.set_data(DIGITAL, YW_LED, 0);
        break;

}
}

void CRecyclingSort::network_thread(CServer* server)
    {
    std::cout << "\nserver started" << std::endl;
    server->start(4618);
    }

