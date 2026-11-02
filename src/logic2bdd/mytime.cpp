//
//  mytime.cpp
//  BDDSampler
//
//  Created by david on 15/07/13.
//  Copyright (c) 2013 David. All rights reserved.
//

#include "mytime.hpp"

#include <chrono>
#include <sstream>
#include <iomanip>

std::string showtime(long ttime) {
    std::ostringstream ost;
    int oneSec  = 1000;
    int oneMin  = 60*oneSec;
    int oneHour = 60*oneMin;
    int oneDay  = 24*oneHour;
    if (ttime >= oneSec)
        if (ttime >= oneMin)
            if (ttime >= oneHour)
                if(ttime >= oneDay)
                    ost << ttime / oneDay << " day, "
                        << (ttime % oneDay) / oneHour << " hou.";
                else
                    ost << ttime / oneHour << " hours, "
                        << std::setw(2) << (ttime % oneHour) / oneMin << " min. ";
                     // << std::setw(2) << (ttime % oneMin)  / oneSec << " sec.";
            else
                ost << std::setw(2) << (ttime / oneMin) << " min,  "
                    << std::setw(2) << ((ttime % oneMin) / oneSec) << " sec";
        else
                ost << std::setw(2) << (ttime / oneSec) << " sec, " << std::setw(3)
                    << std::right << ((ttime % oneSec)) << " ms.";
    else
        ost << std::setw(2) << ttime << " ms.";
    
    return ost.str();
}

// Wall-clock time in milliseconds, only used to measure intervals (std::chrono works
// on every platform, Windows and WebAssembly included).
double get_cpu_time()
{
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

std::string get_timestamp()
{
    std::string res = "";
    
    time_t rawtime;
    struct tm * timeinfo;
    char buffer [80];
    
    time (&rawtime);
    timeinfo = localtime (&rawtime);
    // Wednesday, March 19, 2014 01:06:18 PM
    //strftime (buffer,80,"%A, %B %d, %Y %I:%M:%S %p",timeinfo);
    //strftime (buffer,80,"[%D %T]",timeinfo);
    strftime (buffer,80,"[%T]",timeinfo);
    
    res = buffer;
    return res;
}
