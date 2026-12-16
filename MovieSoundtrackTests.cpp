#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "MovieSoundtrack.h"
#include <filesystem>
#include <fstream>
#include <chrono>

void verifyMovieSoundtrack(const std::filesystem::path& source,const std::filesystem::path& report){
    MovieSoundtrack soundtrack;
    soundtrack.setVolume(0); // Exercise the device transport without an audible test.
    const auto tick=[&]{
        if(!soundtrack.tick()||!soundtrack.error().empty())throw std::runtime_error(soundtrack.error());
        if(soundtrack.queuedOutputBlocks()>4)throw std::runtime_error("Movie output buffering exceeded its bound");
    };
    const auto until=[&](auto condition,int milliseconds){
        const auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(milliseconds);
        while(!condition()){
            if(std::chrono::steady_clock::now()>end)throw std::runtime_error("Movie output transport timed out");
            tick();Sleep(3);
        }
    };
    soundtrack.startFile(source.wstring());
    until([&]{return soundtrack.readyForPlayback();},5000);
    if(!soundtrack.paused()||soundtrack.elapsedSeconds()>.005)
        throw std::runtime_error("Prepared movie audio advanced before play");
    soundtrack.play();
    until([&]{return soundtrack.elapsedSeconds()>.05;},2500);
    soundtrack.pause();tick();
    const double paused=soundtrack.elapsedSeconds();
    Sleep(120);tick();
    if(!soundtrack.paused()||soundtrack.elapsedSeconds()-paused>.04)
        throw std::runtime_error("Paused movie output clock kept advancing");
    soundtrack.play();
    until([&]{return soundtrack.elapsedSeconds()>paused+.05;},2500);
    until([&]{return soundtrack.finished();},8000);
    const double duration=soundtrack.elapsedSeconds();
    if(duration<2||duration>5)throw std::runtime_error("Movie output did not consume the coast fixture duration");
    soundtrack.stop();
    if(soundtrack.readyForPlayback()||soundtrack.queuedOutputBlocks()||soundtrack.elapsedSeconds()!=0)
        throw std::runtime_error("Stopped movie output retained queued audio or its old clock");
    soundtrack.startFile(source.wstring());
    until([&]{return soundtrack.readyForPlayback();},5000);
    if(soundtrack.elapsedSeconds()>.005)throw std::runtime_error("Reopened movie output retained its old clock");
    soundtrack.stop();
    std::ofstream log(report);
    if(!log)throw std::runtime_error("Cannot write movie output receipt");
    log<<"Original soundtrack packets reached the muted native waveform output path.\n"
       <<"Device clock advanced on play, held on pause, resumed and drained at the end.\n"
       <<"Stop and reopen reset the stream clock and queued output.\n"
       <<"This receipt does not establish audible listening quality or video/subtitle synchronization.\n";
}

