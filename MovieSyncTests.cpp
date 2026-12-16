#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "MoviePresentation.h"
#include <fstream>
#include <chrono>

void verifyMovieSync(const std::filesystem::path& source,const std::filesystem::path& report){
    const auto fixture=report.parent_path()/(report.stem().wstring()+L".fixture.srt");
    if(std::filesystem::exists(fixture))throw std::runtime_error("Subtitle fixture already exists");
    struct Cleanup{
        std::filesystem::path file;
        ~Cleanup(){std::error_code ignored;std::filesystem::remove(file,ignored);}
    } cleanup{fixture};
    {
        std::ofstream output(fixture,std::ios::binary);
        output<<"\xef\xbb\xbf"<<"1\r\n00:00:00,000 --> 00:00:00,700\r\n旁白：钟响之前\r\n\r\n"
              <<"2\r\n00:00:00,700 --> 00:00:01,500\r\n主角：先听完。\r\n\r\n";
        if(!output)throw std::runtime_error("Cannot write source-timed subtitle fixture");
    }
    MoviePresentation movie;
    movie.setVolume(0);
    const auto tick=[&]{
        if(!movie.tick()||!movie.error().empty())throw std::runtime_error(movie.error());
        if(const auto frame=movie.frame()){
            const double stamp=static_cast<double>(frame->time)/10000000.0;
            if(stamp>movie.positionSeconds()+.0001||movie.positionSeconds()-stamp>.10)
                throw std::runtime_error("Selected picture departed from its audio-driven presentation time");
        }
    };
    const auto until=[&](auto condition,int milliseconds){
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(milliseconds);
        while(!condition()){
            if(std::chrono::steady_clock::now()>deadline)throw std::runtime_error("Movie synchronization timed out");
            tick();Sleep(3);
        }
    };
    movie.startFile(source,fixture);
    until([&]{return movie.ready();},5000);
    movie.play();
    until([&]{return movie.frame()&&movie.positionSeconds()>.12;},2500);
    if(movie.subtitle().find(L"钟响之前")==std::wstring::npos)
        throw std::runtime_error("Initial subtitle missed its source-time interval");
    movie.pause();tick();
    const auto pausedFrame=movie.frame();
    const auto pausedCaption=movie.subtitle();
    const double pausedPosition=movie.positionSeconds();
    Sleep(120);tick();
    if(!movie.paused()||movie.positionSeconds()!=pausedPosition||!movie.frame()||
       movie.frame()->time!=pausedFrame->time||movie.subtitle()!=pausedCaption)
        throw std::runtime_error("Paused picture and subtitles did not retain one timeline");
    movie.play();
    until([&]{return movie.positionSeconds()>.85;},2500);
    if(!movie.frame()||movie.frame()->time<=pausedFrame->time||
       movie.subtitle().find(L"先听完")==std::wstring::npos)
        throw std::runtime_error("Resumed picture and second subtitle did not follow the source timeline");
    until([&]{return movie.positionSeconds()>1.6;},2500);
    if(!movie.subtitle().empty())throw std::runtime_error("Expired subtitle remained visible");
    until([&]{return movie.finished();},8000);
    movie.stop();
    if(movie.frame()||!movie.subtitle().empty()||movie.positionSeconds()!=0)
        throw std::runtime_error("Stopped presentation retained picture, captions or position");
    std::ofstream log(report);
    if(!log)throw std::runtime_error("Cannot write movie synchronization receipt");
    log<<"Source-timed video and UTF-8 subtitles followed the muted audio-device clock.\n"
       <<"Pause retained picture, caption and timeline; resume changed picture and selected the next cue.\n"
       <<"Expired captions cleared; the actual source drained and stop cleared presentation state.\n"
       <<"This receipt does not establish display frame pacing, audible mix quality or final long-film readiness.\n";
}

