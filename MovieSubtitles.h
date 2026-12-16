#pragma once
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

class MovieSubtitles {
    struct Cue {int64_t start=0,end=0;std::wstring text;};
    std::vector<Cue> cues;
    static int64_t timestamp(const std::string& text){
        if(text.size()!=12||text[2]!=':'||text[5]!=':'||text[8]!=',')
            throw std::runtime_error("Invalid movie subtitle time");
        const auto number=[&](size_t start,size_t length){
            int value=0;
            for(size_t i=start;i<start+length;i++){
                if(text[i]<'0'||text[i]>'9')throw std::runtime_error("Invalid subtitle time digit");
                value=value*10+text[i]-'0';
            }
            return value;
        };
        const int hours=number(0,2),minutes=number(3,2),seconds=number(6,2),milliseconds=number(9,3);
        if(minutes>=60||seconds>=60)throw std::runtime_error("Subtitle time exceeds its clock range");
        return ((int64_t(hours)*60+minutes)*60+seconds)*1000+milliseconds;
    }
    static std::wstring unicode(const std::string& text){
        if(text.empty())return {};
        const int length=static_cast<int>(text.size());
        const int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),length,nullptr,0);
        if(!count)throw std::runtime_error("Movie subtitles are not valid UTF-8");
        std::wstring result(static_cast<size_t>(count),L'\0');
        if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),length,result.data(),count)!=count)
            throw std::runtime_error("Cannot decode movie subtitles");
        return result;
    }
public:
    void clear(){cues.clear();}
    void load(const std::filesystem::path& file){
        std::ifstream input(file,std::ios::binary|std::ios::ate);
        if(!input)throw std::runtime_error("Cannot open movie subtitles");
        const auto length=input.tellg();
        if(length<0||length>512*1024)throw std::runtime_error("Movie subtitle file exceeds its bound");
        std::string bytes(static_cast<size_t>(length),'\0');
        input.seekg(0);input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        if(!input)throw std::runtime_error("Cannot read movie subtitles");
        if(bytes.starts_with("\xef\xbb\xbf"))bytes.erase(0,3);
        std::istringstream lines(bytes);
        const auto line=[&](std::string& value){
            if(!std::getline(lines,value))return false;
            if(!value.empty()&&value.back()=='\r')value.pop_back();
            if(value.find('\0')!=std::string::npos)
                throw std::runtime_error("Movie subtitle line contains an embedded NUL");
            if(value.find_first_not_of(" \t")==std::string::npos)value.clear();
            return true;
        };
        std::vector<Cue> parsed;
        std::string index,timing,body,part;
        while(line(index)){
            if(index.empty())continue;
            if(index.find_first_not_of("0123456789")!=std::string::npos)
                throw std::runtime_error("Invalid movie subtitle cue number");
            Cue cue;
            try{
                if(!line(timing)||timing.size()!=29||timing.compare(12,5," --> ")!=0)
                    throw std::runtime_error("Invalid movie subtitle cue interval");
                cue.start=timestamp(timing.substr(0,12));
                cue.end=timestamp(timing.substr(17,12));
                if(cue.end<=cue.start)
                    throw std::runtime_error("Movie subtitle end must follow its start");
                if(!parsed.empty()&&cue.start<parsed.back().start)
                    throw std::runtime_error("Movie subtitle start precedes the previous cue start");
            }catch(const std::runtime_error& error){
                throw std::runtime_error("Movie subtitle entry "+std::to_string(parsed.size()+1)+": "+error.what());
            }
            body.clear();
            while(line(part)&&!part.empty()){if(!body.empty())body+='\n';body+=part;}
            if(body.empty())throw std::runtime_error("Movie subtitle cue has no text");
            cue.text=unicode(body);parsed.push_back(std::move(cue));
        }
        cues=std::move(parsed);
    }
    std::wstring at(double seconds) const{
        if(!std::isfinite(seconds))throw std::runtime_error("Invalid movie subtitle clock");
        if(seconds<0)return {};
        std::wstring result;
        for(const auto& cue:cues){
            if(seconds<static_cast<double>(cue.start)/1000.0)break;
            if(seconds<static_cast<double>(cue.end)/1000.0){
                if(!result.empty())result+=L'\n';
                result+=cue.text;
            }
        }
        return result;
    }
};

