#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "MovieAudio.h"
#include <filesystem>
#include <fstream>
#include <cmath>

void verifyMovieAudio(const std::filesystem::path& source,const std::filesystem::path& report){
    MovieAudioDecoder decoder;
    decoder.startFile(source.wstring());
    std::shared_ptr<const MovieAudioChunk> first;
    uint64_t frames=0,energy=0;
    int64_t previous=0;
    uint32_t rate=0,channels=0;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    for(;;){
        if(std::chrono::steady_clock::now()>deadline)throw std::runtime_error("Movie audio decoding timed out");
        const auto chunk=decoder.read(true);
        if(!decoder.error().empty())throw std::runtime_error(decoder.error());
        if(!chunk){
            if(decoder.finished())break;
            throw std::runtime_error("Movie audio returned neither a packet nor a terminal state");
        }
        if(!first){first=chunk;rate=chunk->sampleRate;channels=chunk->channels;previous=chunk->time;}
        if(chunk->sampleRate!=rate||chunk->channels!=channels||chunk->time<previous||
           !chunk->frames()||chunk->pcm.size()%channels)
            throw std::runtime_error("Movie audio lost its sample layout or presentation ordering");
        if(decoder.queuedChunks()>8)throw std::runtime_error("Movie audio prefetch exceeded its bound");
        frames+=chunk->frames();previous=chunk->time;
        for(const int16_t sample:chunk->pcm)energy+=static_cast<uint64_t>(std::abs(static_cast<int>(sample)));
    }
    if(!first||frames<rate*2ull||!energy)
        throw std::runtime_error("Movie soundtrack did not decode enough actual nonzero audio");
    decoder.stop();
    if(decoder.read())throw std::runtime_error("Stopped movie audio retained queued packets");
    decoder.startFile(source.wstring());
    const auto restart=decoder.read(true);
    if(!decoder.error().empty())throw std::runtime_error(decoder.error());
    if(!restart||restart->time!=first->time||restart->pcm!=first->pcm)
        throw std::runtime_error("Movie soundtrack restart changed its initial packet");
    decoder.stop();
    // The existing companion MP4 has video but deliberately no audio stream.
    const auto videoOnly=source.parent_path()/L"archive-coast-v1.mp4";
    if(!std::filesystem::is_regular_file(videoOnly))throw std::runtime_error("Video-only fixture is missing");
    decoder.startFile(videoOnly.wstring());
    const auto unexpected=decoder.read(true);
    if(unexpected||decoder.error().empty())
        throw std::runtime_error("A missing soundtrack was treated as successful silent playback");
    decoder.stop();
    std::ofstream log(report);
    if(!log)throw std::runtime_error("Cannot write movie audio receipt");
    log<<"Movie soundtrack decoded to ordered PCM packets containing actual signal.\n"
       <<"Native sample layout was retained, prefetch stayed bounded, restart restored its first packet.\n"
       <<"Stopping discarded queued samples; the video-only source reported its missing soundtrack.\n"
       <<"This receipt does not establish speaker output, A/V sync, or final film quality.\n";
}

