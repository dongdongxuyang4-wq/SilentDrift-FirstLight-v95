#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "Movie.h"
#include "Assets.h"
#include <filesystem>
#include <fstream>
#include <cmath>

void verifyMovies(const std::filesystem::path& report){
    MovieDecoder decoder;
    decoder.start(embeddedResource(2001));
    const auto at=[&](double time){
        auto frame=decoder.frameAt(time,true);
        const auto error=decoder.error();
        if(!error.empty())throw std::runtime_error(error);
        if(!frame)throw std::runtime_error("Embedded MP4 returned no decoded frame: "+decoder.positionDescription());
        if(frame->width!=832||frame->height!=480||frame->pixels.size()!=size_t(832)*480*4)
            throw std::runtime_error("Embedded MP4 dimensions changed");
        if(decoder.queuedFrames()>3)throw std::runtime_error("Decoded movie prefetch exceeded its limit");
        return frame;
    };
    const auto first=at(0);
    if(first->time!=0)throw std::runtime_error("Movie did not start at its first frame");
    for(const double time:{.5,1.5,2.5}){
        const auto frame=at(time);
        const auto wanted=static_cast<LONGLONG>(time*10000000);
        if(std::abs(frame->time-wanted)>10000)throw std::runtime_error("Movie frame did not match its presentation time");
        if(frame->pixels==first->pixels)throw std::runtime_error("Moving MP4 stayed frozen on the first frame");
    }
    const auto last=at(10);
    if(std::abs(last->time-static_cast<LONGLONG>(80.0/24.0*10000000))>10000)
        throw std::runtime_error("Movie end did not retain the actual final frame");
    const auto rewound=at(0);
    if(rewound->time!=0||rewound->pixels!=first->pixels)
        throw std::runtime_error("Replaying the movie did not restore the original first frame");
    decoder.stop();
    decoder.start(embeddedResource(2001));
    const auto restarted=at(0);
    if(restarted->time!=0||restarted->pixels!=first->pixels)
        throw std::runtime_error("Stopping and reopening the movie changed its first frame");
    decoder.stop();
    std::ofstream log(report);
    const auto fixture=report.parent_path()/(report.stem().wstring()+L".fixture.mp4");
    if(std::filesystem::exists(fixture))throw std::runtime_error("Movie fixture already exists");
    struct RemoveFixture {
        std::filesystem::path path;
        ~RemoveFixture(){std::error_code ignored;std::filesystem::remove(path,ignored);}
    } removeFixture{fixture};
    {
        const auto bytes=embeddedResource(2001);
        std::ofstream file(fixture,std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        if(!file)throw std::runtime_error("Cannot write isolated movie file fixture");
    }
    decoder.startFile(fixture.wstring());
    const auto externalFirst=at(0);
    if(externalFirst->pixels!=first->pixels)throw std::runtime_error("Movie file decoding changed the first image");
    const auto externalLast=at(10);
    if(externalLast->time!=last->time||externalLast->pixels!=last->pixels)
        throw std::runtime_error("Movie file decoding changed the final image");
    const auto externalRewind=at(0);
    if(externalRewind->pixels!=first->pixels)throw std::runtime_error("Movie file rewind did not restore its first image");
    decoder.stop();
    if(!log)throw std::runtime_error("Cannot write movie decoder receipt");
    log<<"Embedded coast MP4 decoded at its source dimensions.\n"
       <<"Timed frames contain motion; end, seek and reopen retain the expected images.\n"
       <<"Queued decoded frames stayed within the configured limit at sampled points.\n"
       <<"Independent movie file decoding and rewind retained the same images.\n";
}
