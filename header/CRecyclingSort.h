#pragma once

#include "CBase4618.h"
#include "server.h"



class CRecyclingSort : public CBase4618
{
private:
    CServer _server;
    cv::VideoCapture _cam;
    CControlPi _com;
    bool _exit_cond;
    bool _raw_img_f;
    bool _already_init;
    bool _already_init_or;
    bool _already_init_gr;
    bool _already_init_yw;
    bool _already_init_bl;
    bool _manual_mode;
    bool _start;

    //counters
    int _orange;
    int _green;
    int _blue;
    int _yellow;

    //buttons
    bool _start_button;
    bool _orange_button;
    bool _green_button;
    bool _yellow_button;
    bool _blue_button;

    //manual sort
    bool _man_sort_or;
    bool _man_sort_gr;
    bool _man_sort_yw;
    bool _man_sort_bl;

    //button flags
    bool _last_orange_button;
    bool _last_green_button;
    bool _last_yellow_button;
    bool _last_blue_button;
    bool _last_manual_button;
    bool _last_start_button;

    //ball flags
    bool _orange_flag;
    bool _green_flag;
    bool _yellow_flag;
    bool _blue_flag;
    bool _no_ball_flag;
    bool _button_trigger;

    double _orange_start;
    double _green_start;
    double _yellow_start;
    double _blue_start;
    double _no_ball_start;
    double _ball_timing_start;
    double _sleep_start;

    int _ball_colour;
    int _last_ball_colour;
    int _temp_colour;
    bool _start_ball_timer;

    double _tick_frequency;

    std::vector<std::string> _command;

    //Mats
    cv::Mat _raw, _hsv, _orange_sort, _blue_sort, _green_sort, _yellow_sort;
    int _orange_h_min, _orange_h_max, _blue_h_min, _blue_h_max, _green_h_min, _green_h_max, _yellow_h_min, _yellow_h_max,_s_min, _s_max, _v_min, _v_max;
    std::vector <cv::Mat> _hsv_ch;

    cv::Mat _cam_mask;

    cv::Mat raw_cam();
    void if_ball();
    void servo_init();
    void sort_ball(int colour);
    void manual_sort(int colour);
    void gpio();
    void update();
    void draw();
    void user_sleep(double time);
    void reset_counter();
    void turn_led(int colour);
    static void network_thread(CServer* server);

public:

    CRecyclingSort();

    ~CRecyclingSort();

    void run();
};
