#pragma once
#include "Movie.h"
#include "MovieSoundtrack.h"
#include "MovieSubtitles.h"

// A complete mastered MP4 and its selected SRT share the audio device clock.
// This has no save-state or gameplay transitions; the caller owns handoff.
class MoviePresentation {
    MovieDecoder picture;
    MovieSoundtrack soundtrack;
    MovieSubtitles subtitles;
    std::shared_ptr<const MovieFrame> displayed;
    std::wstring caption;
    std::string failure;
    bool active=false,wantsPlay=false,originKnown=false,frozen=false;
    double videoOrigin=0,position=0,frozenSourceTime=0;
    void fail(std::string message){
        failure=std::move(message);
        picture.stop();soundtrack.stop();displayed.reset();caption.clear();active=false;
    }
public:
    MoviePresentation()=default;
    MoviePresentation(const MoviePresentation&)=delete;
    MoviePresentation& operator=(const MoviePresentation&)=delete;
    ~MoviePresentation(){stop();}
    void startFile(const std::filesystem::path& movie,const std::filesystem::path& track){
        stop();failure.clear();
        subtitles.load(track);
        picture.startFile(movie.wstring());soundtrack.startFile(movie.wstring());active=true;
    }
    void stop(){
        picture.stop();soundtrack.stop();subtitles.clear();displayed.reset();caption.clear();
        active=wantsPlay=originKnown=frozen=false;videoOrigin=position=frozenSourceTime=0;
    }
    void setVolume(int percent){soundtrack.setVolume(percent);}
    bool ready() const{return active&&originKnown&&soundtrack.readyForPlayback();}
    void play(){wantsPlay=true;frozen=false;if(ready())soundtrack.play();}
    void pause(){
        wantsPlay=false;soundtrack.pause();
        if(ready()){frozenSourceTime=soundtrack.sourceTimeSeconds();frozen=true;}
    }
    bool tick(){
        if(!active)return failure.empty();
        if(!soundtrack.tick()){fail(soundtrack.error());return false;}
        const auto audioError=soundtrack.error(),videoError=picture.error();
        if(!audioError.empty()||!videoError.empty()){
            fail(audioError.empty()?videoError:audioError);return false;
        }
        if(!originKnown){
            const auto first=picture.frameAt(0);
            if(first){videoOrigin=static_cast<double>(first->sourceTime)/10000000.0;originKnown=true;}
        }
        if(!ready())return true;
        if(wantsPlay&&soundtrack.paused())soundtrack.play();
        const double sourceTime=frozen?frozenSourceTime:soundtrack.sourceTimeSeconds();
        const double relative=sourceTime-videoOrigin;
        position=std::max(0.0,relative);
        // An actual audio lead is not a reason to show a future video frame.
        // Until the first picture timestamp, the caller retains its transition.
        if(relative<0){displayed.reset();caption.clear();return true;}
        displayed=picture.frameAt(relative);
        caption=subtitles.at(relative);
        if(soundtrack.finished()&&!picture.finished()){
            const auto next=picture.nextFrameSeconds();
            if(next>=0&&next>relative+.0001){
                fail("Movie soundtrack ends before the remaining picture; remaster the source");
                return false;
            }
        }
        return true;
    }
    bool paused() const{return !wantsPlay;}
    bool finished(){return active&&soundtrack.finished()&&picture.finished();}
    double positionSeconds() const{return position;}
    std::shared_ptr<const MovieFrame> frame() const{return displayed;}
    const std::wstring& subtitle() const{return caption;}
    const std::string& error() const{return failure;}
};

