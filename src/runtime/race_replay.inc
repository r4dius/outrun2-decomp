// Race replays (runtime/race_replay.hpp), part of game_host.cpp (<filesystem> through game_folder.hpp).
namespace {
#if defined(OR2_DEV_REPLAY)||defined(OR2_HOST_HOOKS)
constexpr bool ReplayBuild=true;
#else
constexpr bool ReplayBuild=false;
#endif
constexpr std::uint32_t ReplayVersion=1u;
constexpr std::uint8_t RecordInput=1u,RecordCheckpoint=2u,RecordEnd=3u;
// One pad on file: connected, held, down, up, left x/y, right x/y.
constexpr std::size_t ReplayPadBytes=1+8*3+4*4;
constexpr std::uint64_t ReplayClockFrequency=60000000ull,ReplayClockStep=ReplayClockFrequency/60u;
unsigned fixed_capture_hz=60u;
std::uint64_t fixed_capture_step=ReplayClockStep;
void put_le(std::vector<std::uint8_t>& o,std::uint64_t v,unsigned n){for(unsigned k=0;k<n;++k)o.push_back(std::uint8_t(v>>(8*k)));}
std::uint64_t get_le(const std::uint8_t* p,unsigned n){std::uint64_t v=0;for(unsigned k=0;k<n;++k)v|=std::uint64_t(p[k])<<(8*k);return v;}
std::uint32_t tag(const char t[5]){return std::uint32_t(std::uint8_t(t[0]))|std::uint32_t(std::uint8_t(t[1]))<<8|std::uint32_t(std::uint8_t(t[2]))<<16|std::uint32_t(std::uint8_t(t[3]))<<24;}
std::string trimmed(std::string s){
    while(!s.empty()&&(s.back()==10||s.back()==13||s.back()==32||s.back()==9))s.pop_back();
    std::size_t a=0;while(a<s.size()&&(s[a]==32||s[a]==9))++a;return s.substr(a);
}
bool read_whole(const std::string& path,std::vector<std::uint8_t>& out){
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    out.clear();std::uint8_t b[65536];std::size_t n;
    while((n=std::fread(b,1,sizeof b,f))>0)out.insert(out.end(),b,b+n);
    std::fclose(f);return true;
}
bool write_whole(const std::string& path,const std::vector<std::uint8_t>& bytes){
    std::FILE* f=std::fopen(path.c_str(),"wb");if(!f)return false;
    const bool ok=bytes.empty()||std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size();
    return std::fclose(f)==0&&ok;
}
std::string in_home(const std::string& name){
    if(name.empty())return home()+"/replay.or2r";
    if(name[0]=='/'||name[0]=='\\'||name.find(':')!=std::string::npos)return name;   // absolute, or a device path (sdmc:/)
    return home()+"/"+name;
}
std::map<std::string,std::string> ini_lines(const std::string& text){
    std::map<std::string,std::string> m;std::size_t p=0;
    while(p<text.size()){auto e=text.find('\n',p);if(e==std::string::npos)e=text.size();
        const auto line=trimmed(text.substr(p,e-p));const auto eq=line.find('=');
        if(eq!=std::string::npos&&line[0]!=';'&&line[0]!='#')m[trimmed(line.substr(0,eq))]=trimmed(line.substr(eq+1));
        p=e+1;}
    return m;
}
// The state a checkpoint compares: mode, race frames, the CRT random state, the player's car.
InputReplay::Checkpoint replay_state(const GameHost& s){
    InputReplay::Checkpoint c;
    if(!s.runtime)return c;
    const auto& r=*s.runtime;
    c.mode=r.mode_state.current;c.race_frames=r.race.frames_8367f4;
    std::uint32_t h=0x811c9dc5u;
    auto mix=[&h](const std::uint8_t* p,std::size_t n){for(std::size_t k=0;k<n;++k){h^=p[k];h*=0x01000193u;}};
    const std::uint32_t words[]{c.mode,c.race_frames,r.event_function36.pc_crt_random_state};
    for(const auto w:words){std::uint8_t b[4]{std::uint8_t(w),std::uint8_t(w>>8),std::uint8_t(w>>16),std::uint8_t(w>>24)};mix(b,4);}
    const auto& car=r.event_function36.car_select.car_799d18;mix(car.data(),car.size());
    c.hash=h;return c;
}
}
InputReplay& input_replay(){static InputReplay r;return r;}
void InputReplay::say(const char* format,...){
    char line[1024];std::va_list a;va_start(a,format);std::vsnprintf(line,sizeof line,format,a);va_end(a);
    std::fprintf(stderr,"[replay] %s\n",line);
    if(log){
        const auto start=OR2_ENV_ON("OR2_TRACE_GOAL_CPU")&&frame_profile_hitches()?OR2_PROFILE_TICK():0u;
        std::fprintf(log,"%s\n",line);std::fflush(log);
        if(start)hitch_frame().add(profile_key(ProfileEvent,3022u,0u),OR2_PROFILE_TICK()-start);
    }
}
void InputReplay::load(){
    if(loaded)return;
    loaded=true;
    if(!ReplayBuild)return;
    // Items: replay.txt's lines, then OR2_REPLAY's comma-separated items (PC).
    std::vector<std::string> items;
    if(std::FILE* f=std::fopen((home()+"/replay.txt").c_str(),"rb")){
        char line[1024];
        while(std::fgets(line,sizeof line,f)){const std::string l(line);if(trimmed(l).empty()||trimmed(l)[0]=='#')continue;
            std::size_t p=0;while(p<=l.size()){auto c=l.find(',',p);if(c==std::string::npos)c=l.size();const auto t=trimmed(l.substr(p,c-p));if(!t.empty())items.push_back(t);p=c+1;}}
        std::fclose(f);
    }
    if(const char* e=std::getenv("OR2_REPLAY");e&&*e){
        items.clear();const std::string text(e);std::size_t p=0;
        while(p<=text.size()){auto c=text.find(',',p);if(c==std::string::npos)c=text.size();const auto t=trimmed(text.substr(p,c-p));if(!t.empty())items.push_back(t);p=c+1;}
    }
    if(items.empty())return;
    std::string name;Mode m=Mode::Off;
    for(const auto& item:items){
        const auto eq=item.find('=');
        const std::string key=eq==std::string::npos?item:trimmed(item.substr(0,eq)),value=eq==std::string::npos?std::string{}:trimmed(item.substr(eq+1));
        if(eq==std::string::npos){
            const auto colon=item.find(':');const auto word=colon==std::string::npos?item:item.substr(0,colon);
            if(word=="record"||word=="play"){m=word=="record"?Mode::Record:Mode::Play;if(colon!=std::string::npos)name=item.substr(colon+1);}
            else if(m!=Mode::Off&&name.empty())name=item;   // the older form: the file on the second line
        }
        else if(key=="mode")m=value=="record"?Mode::Record:value=="play"?Mode::Play:Mode::Off;
        else if(key=="file")name=value;
        else if(key=="stop")stop_at_race=value=="race";
        else if(key=="exit")exit_at_end=value!="0";
        else if(key=="loads")async_loads=value=="async";
        else if(key=="check")check_every=std::max(1u,unsigned(std::strtoul(value.c_str(),nullptr,10)));
        else if(key=="diag"){std::size_t at=0;
            while(at<value.size()){const auto end=value.find(';',at);const auto row=value.substr(at,end==std::string::npos?std::string::npos:end-at);
                const auto colon=row.find(':');
                if(colon!=std::string::npos)diag_script.emplace_back(std::strtoull(row.c_str(),nullptr,10),trimmed(row.substr(colon+1)));
                if(end==std::string::npos)break;at=end+1;}}
    }
    if(m==Mode::Off)return;
    path=in_home(name);
    if(m==Mode::Record){
        // A recording never replaces another one: FILE-2, FILE-3... when FILE exists.
        {namespace fs=std::filesystem;std::error_code ec;fs::create_directories(fs::path(path).parent_path(),ec);
         const std::string base=path;for(unsigned n=2;fs::exists(path,ec)&&n<1000u;++n){
             const auto dot=base.find_last_of('.'),slash=base.find_last_of("/\\");
             path=dot!=std::string::npos&&(slash==std::string::npos||dot>slash)?base.substr(0,dot)+"-"+std::to_string(n)+base.substr(dot):base+"-"+std::to_string(n);}
         log_path=path+".record.log";log=std::fopen(log_path.c_str(),"wb");}
        file=std::fopen(path.c_str(),"wb");
        if(!file){say("cannot write %s: replay off",path.c_str());return;}
        mode=Mode::Record;
        say("recording %s (stop %s, checkpoint every %u frames)",path.c_str(),stop_at_race?"at the race end":"at the exit",check_every);
        return;
    }
    // A timing replay can use the platform's game log exclusively. On Switch a
    // second log would flush to the SD card on the same frame as a mode change.
    if(!OR2_ENV_ON("OR2_REPLAY_LOG_IN_GAME_LOG")){
        log_path=path+".play.log";log=std::fopen(log_path.c_str(),"wb");
    }
    std::vector<std::uint8_t> b;
    if(!read_whole(path,b)||b.size()<8u||get_le(b.data(),4)!=tag("OR2R")){say("cannot read %s (not a replay): replay off",path.c_str());return;}
    if(get_le(b.data()+4,4)!=ReplayVersion){say("%s: version %u, this build reads %u: replay off",path.c_str(),unsigned(get_le(b.data()+4,4)),unsigned(ReplayVersion));return;}
    std::size_t p=8;bool ok=true;
    while(ok&&p+8u<=b.size()){
        const auto t=std::uint32_t(get_le(b.data()+p,4));const auto size=std::uint32_t(get_le(b.data()+p+4,4));p+=8;
        const std::size_t end=size==0xffffffffu?b.size():p+size;
        if(end>b.size()){ok=false;break;}
        if(t==tag("OPTS"))recorded_options.assign(reinterpret_cast<const char*>(b.data()+p),end-p);
        else if(t==tag("INFO"))say("recorded by: %s",std::string(reinterpret_cast<const char*>(b.data()+p),end-p).c_str());
        else if(t==tag("SAVE")&&end-p>=4u){
            std::size_t q=p;const auto count=get_le(b.data()+q,4);q+=4;
            for(std::uint64_t i=0;i<count&&ok;++i){
                if(q+2u>end){ok=false;break;}const auto n=std::size_t(get_le(b.data()+q,2));q+=2;
                if(q+n+4u>end){ok=false;break;}std::string file_name(reinterpret_cast<const char*>(b.data()+q),n);q+=n;
                const auto bytes=std::size_t(get_le(b.data()+q,4));q+=4;
                if(q+bytes>end){ok=false;break;}
                recorded_save.emplace_back(file_name,std::vector<std::uint8_t>(b.begin()+std::ptrdiff_t(q),b.begin()+std::ptrdiff_t(q+bytes)));q+=bytes;
            }
        }
        else if(t==tag("FRMS")){
            std::size_t q=p;
            while(q<end){
                const auto kind=b[q++];
                if(kind==RecordInput){
                    if(q+ReplayPadBytes+1u>end){ok=false;break;}
                    Frame f;const auto* d=b.data()+q;
                    f.pad.connected=d[0]!=0;f.pad.held=get_le(d+1,8);f.pad.down=get_le(d+9,8);f.pad.up=get_le(d+17,8);
                    f.pad.left={std::int32_t(get_le(d+25,4)),std::int32_t(get_le(d+29,4))};
                    f.pad.right={std::int32_t(get_le(d+33,4)),std::int32_t(get_le(d+37,4))};
                    q+=ReplayPadBytes;const std::size_t n=b[q++];
                    if(q+n>end){ok=false;break;}
                    f.keys.assign(b.begin()+std::ptrdiff_t(q),b.begin()+std::ptrdiff_t(q+n));q+=n;
                    inputs.push_back(std::move(f));
                }else if(kind==RecordCheckpoint){
                    if(q+16u>end){ok=false;break;}
                    const auto* d=b.data()+q;q+=16;
                    checkpoints[get_le(d,4)]={std::uint32_t(get_le(d+4,4)),std::uint32_t(get_le(d+8,4)),std::uint32_t(get_le(d+12,4))};
                }else if(kind==RecordEnd){if(q+4u>end){ok=false;break;}q+=4;had_end=true;}
                else{ok=false;break;}
            }
        }
        p=end;
    }
    if(!ok)say("%s: cut short after %zu frames (the recording did not end cleanly?): playing what is there",path.c_str(),inputs.size());
    mode=Mode::Play;
    say("playing %s: %zu frames, %zu checkpoints, %zu savegame files%s",path.c_str(),inputs.size(),checkpoints.size(),recorded_save.size(),
        exit_at_end?", quits at the end":", then the real pad");
    // options.ini differences (the run may then differ: pad layout, enhancements, frame rate).
    std::vector<std::uint8_t> now;std::string now_text;
    if(read_whole(home()+"/options.ini",now))now_text.assign(now.begin(),now.end());
    const auto a=ini_lines(recorded_options),c=ini_lines(now_text);unsigned differ=0;
    for(const auto& [k,v]:a){const auto it=c.find(k);if(it==c.end()||it->second!=v){++differ;say("options.ini: %s=%s when recorded, %s now",k.c_str(),v.c_str(),it==c.end()?"absent":it->second.c_str());}}
    for(const auto& [k,v]:c)if(!a.count(k)){++differ;say("options.ini: %s absent when recorded, %s now",k.c_str(),v.c_str());}
    if(!differ)say("options.ini: same as when recorded");
}
void InputReplay::bind(GameHost& host,platform::NativeRuntimePlatform& p){
    // Development: OR2_HOST_FIXEDCLOCK (scripted host / Windows runs) takes the same game clock
    // without a replay, so a scripted race starts on the same frame every run.
    const bool fixed=std::getenv("OR2_HOST_FIXEDCLOCK")!=nullptr;
    if(!active()&&!fixed)return;
    // One 60 Hz tick per frame: frame_begin() moves the clock a step at each frame; the reads
    // inside a frame move it a 1/60 ms guard each (the loop's wait, 449430), always less than
    // half a step, from half a step in: the game counts exactly one tick per frame. The
    // platform's user, sleep and main loop stay (the wait never has to sleep).
    // A recorded replay always remains a 60 Hz input stream. An accelerated
    // host capture may explicitly exercise display-only frames at 120 Hz.
    fixed_capture_hz=60u;
    if(!active())if(const char* hz=std::getenv("OR2_HOST_FRAME_HZ"))fixed_capture_hz=std::clamp(unsigned(std::strtoul(hz,nullptr,10)),60u,1000u);
    fixed_capture_step=ReplayClockFrequency/fixed_capture_hz;
    const bool wall_clock=active()&&OR2_ENV_ON("OR2_REPLAY_WALL_CLOCK");
    if(!wall_clock){
        p.frequency=[](void*)->std::uint64_t{return ReplayClockFrequency;};
        p.ticks=[](void*)->std::uint64_t{auto& r=input_replay();
            if(r.clock_reads<std::min<std::uint64_t>(400u,fixed_capture_step/(ReplayClockFrequency/60000u)*2u/5u))++r.clock_reads;
            return r.clock_frame*fixed_capture_step+fixed_capture_step/2u+r.clock_reads*(ReplayClockFrequency/60000u);};
    }
    platform::dev_hooks().fixed_clock=true;                       // wall-clock budgets: 1 ms per call
    if(active()||!std::getenv("OR2_HOST_BUDGETED_BANKS"))
        platform::retail_asset_set_background_synchronous(true);  // loads in the same frames every run (OR2_HOST_BUDGETED_BANKS: keep the budget)
    host.movie_clock_reset=[this]{movie_start=clock_frame;};
    host.movie_clock_read=[this](bool& paused){paused=false;return double(clock_frame-movie_start)/fixed_capture_hz;};
    host.audio_frame_clock=true;   // the movie's audio is mixed at the same rate (GameHost::audio_frame_clock)
    if(wall_clock)
        say("game clock: wall clock; synchronous loads%s; fixed 1 ms budgets",async_loads?" until the race":"");
    else
        say("game clock: %u display Hz; synchronous loads%s; fixed 1 ms budgets",fixed_capture_hz,async_loads?" until the race":"");
}
std::string InputReplay::save_directory(const std::string& normal){
    if(!active())return normal;
    save_taken=true;
    namespace fs=std::filesystem;std::error_code ec;
    const std::string own=home()+"/cache/replay/savegame";
    fs::create_directories(own,ec);
    for(const auto& e:fs::directory_iterator(own,ec))if(e.is_regular_file(ec))fs::remove(e.path(),ec);
    if(mode==Mode::Record){
        // The player's savegame as it is now: stored in the replay, and the run's own copy.
        std::vector<std::string> names;
        for(const auto& e:fs::directory_iterator(normal,ec))if(e.is_regular_file(ec))names.push_back(e.path().filename().string());
        std::sort(names.begin(),names.end());
        for(const auto& n:names){std::vector<std::uint8_t> bytes;if(read_whole(normal+"/"+n,bytes))recorded_save.emplace_back(n,std::move(bytes));}
    }
    for(const auto& [n,bytes]:recorded_save)if(!write_whole(own+"/"+n,bytes))say("cannot write %s/%s",own.c_str(),n.c_str());
    const std::string from=mode==Mode::Record?", taken from "+normal:std::string{};
    say("savegame: the replay's own copy in %s (%zu files%s)",own.c_str(),recorded_save.size(),from.c_str());
    return own;
}
PadSnapshot InputReplay::sample(GameHost& s,const PadSnapshot& live){
    if(!loaded)load();
    if(!active())return live;
    if(!keys_bound){
        // The host reads the keyboard several times per frame: it gets this frame's keys.
        keys_bound=true;live_keys=std::move(s.read_keys);
        s.read_keys=[this](std::array<std::uint8_t,256>& k){k=keys;};
    }
    keys.fill(0);
    if(mode==Mode::Record){
        if(!file){if(live_keys)live_keys(keys);return live;}   // stopped (stop=race): the real input
        if(!header_written){
            header_written=true;
            if(!save_taken)(void)save_directory(platform::save_folder(home()));   // not called yet: the frontend did not open
            std::vector<std::uint8_t> h;put_le(h,tag("OR2R"),4);put_le(h,ReplayVersion,4);
            auto section=[&h](const char* t,const std::vector<std::uint8_t>& bytes){put_le(h,tag(t),4);put_le(h,bytes.size(),4);h.insert(h.end(),bytes.begin(),bytes.end());};
            const std::string info=product().title;section("INFO",std::vector<std::uint8_t>(info.begin(),info.end()));
            std::vector<std::uint8_t> options;(void)read_whole(home()+"/options.ini",options);section("OPTS",options);
            std::vector<std::uint8_t> save;put_le(save,recorded_save.size(),4);
            for(const auto& [n,bytes]:recorded_save){put_le(save,n.size(),2);save.insert(save.end(),n.begin(),n.end());put_le(save,bytes.size(),4);save.insert(save.end(),bytes.begin(),bytes.end());}
            section("SAVE",save);
            put_le(h,tag("FRMS"),4);put_le(h,0xffffffffu,4);
            if(std::fwrite(h.data(),1,h.size(),file)!=h.size()){say("write failed: recording stopped");close();return live;}
        }
        std::array<std::uint8_t,256> k{};if(live_keys)live_keys(k);
        std::vector<std::uint8_t> r;r.push_back(RecordInput);
        r.push_back(live.connected?1u:0u);put_le(r,live.held,8);put_le(r,live.down,8);put_le(r,live.up,8);
        put_le(r,std::uint32_t(live.left.x),4);put_le(r,std::uint32_t(live.left.y),4);put_le(r,std::uint32_t(live.right.x),4);put_le(r,std::uint32_t(live.right.y),4);
        const auto at=r.size();r.push_back(0u);
        for(unsigned d=1;d<256u&&r[at]<255u;++d)if(k[d]&0x80u){r.push_back(std::uint8_t(d));++r[at];}
        if(std::fwrite(r.data(),1,r.size(),file)!=r.size()){say("write failed: recording stopped");close();return live;}
        keys=k;
        if(++frames%600u==0u)std::fflush(file);
        return live;
    }
    // Play. L+R+Plus on the real pad still quits.
    const auto exit_mask=PadPlus|PadL|PadR;
    if((live.held&exit_mask)==exit_mask){if(!exit_flag)say("frame %llu: stopped from the pad",(unsigned long long)frames);exit_flag=true;}
    if(frames>=inputs.size()){
        if(!finished){
            finished=true;
            const char* status=mismatches?"DESYNC":had_end?"OK":"SHORT";
            say("end of the replay after %llu frames: %llu checkpoints checked, %llu differ%s",(unsigned long long)frames,
                (unsigned long long)checked,(unsigned long long)mismatches,exit_at_end?"; quitting":"; the real pad takes over");
            say("replay-result mode=play frames=%llu checkpoints=%llu mismatches=%llu first_mismatch=%lld status=%s",(unsigned long long)frames,
                (unsigned long long)checked,(unsigned long long)mismatches,mismatches?(long long)first_mismatch:-1ll,status);
            if(exit_at_end)exit_flag=true;
        }
        if(live_keys)live_keys(keys);
        return exit_at_end?PadSnapshot{}:live;
    }
    const auto& f=inputs[std::size_t(frames++)];
    for(const auto d:f.keys)keys[d]=0x80u;
    return f.pad;
}
void InputReplay::after_sample(GameHost& s){
    if(!active()||!s.runtime||finished)return;
    const std::uint64_t f=frames;   // the frame just sampled, counted from 1
#if OR2_GAMEPLAY_DIAGNOSTICS
    while(diag_next<diag_script.size()&&diag_script[diag_next].first<=f){const auto& d=diag_script[diag_next++];
        say("frame %llu: %s accepted=%u",(unsigned long long)f,d.second.c_str(),unsigned(pf::gameplay_diag::command(d.second.c_str())));}
#endif
    const auto now=replay_state(s);
    const bool changed=now.mode!=last_mode;
    if(changed){
        say("frame %llu: mode %u -> %u",(unsigned long long)f,last_mode==~0u?0u:last_mode,now.mode);
        const auto& r=*s.runtime;
        if(now.mode==16u&&!in_race){in_race=true;race_ended=false;
            if(async_loads){platform::retail_asset_set_background_synchronous(false);say("frame %llu: background loads from here",(unsigned long long)f);}
            say("frame %llu: race start (variant %u, course preset %u)",(unsigned long long)f,unsigned(r.game_mode.game_variant),unsigned(r.start_mode.course_preset));}
        if(in_race&&platform::native_race_end_mode_active(now.mode)&&!race_ended){race_ended=true;in_race=false;
            say("frame %llu: race end, mode %u, race time %u frames (%.2f s)",(unsigned long long)f,now.mode,now.race_frames,double(now.race_frames)/60.0);}
        last_mode=now.mode;
    }
    if(f%1800u==0u){const auto& r=*s.runtime;   // progress, every 30 s of game
        say("frame %llu: mode %u (child %u, START %u/%u), race frames %u",(unsigned long long)f,now.mode,unsigned(r.event_function36.state2_selector_child_state),
            unsigned(r.start_mode.active),unsigned(r.start_mode.stage),now.race_frames);}
    if(changed||f%check_every==0u){
        if(mode==Mode::Record&&file){
            std::vector<std::uint8_t> r;r.push_back(RecordCheckpoint);put_le(r,f,4);put_le(r,now.mode,4);put_le(r,now.race_frames,4);put_le(r,now.hash,4);
            (void)std::fwrite(r.data(),1,r.size(),file);
        }
    }
    if(mode==Mode::Play){
        // A checkpoint of the recording at this frame (the recording's mode changes included).
        if(const auto it=checkpoints.find(f);it!=checkpoints.end()){
            ++checked;const auto& want=it->second;
#if OR2_GAMEPLAY_DIAGNOSTICS
            // The platform logger records the trace without flushing the replay file on the game thread.
            if(OR2_ENV_ON("OR2_REPLAY_TRACE_CHECKPOINTS"))
                std::fprintf(stderr,"[replay] frame %llu: checkpoint mode %u race frames %u state %08x\n",
                    (unsigned long long)f,now.mode,now.race_frames,now.hash);
#endif
            if(want.mode!=now.mode||want.race_frames!=now.race_frames||want.hash!=now.hash){
                if(++mismatches==1u)first_mismatch=f;
                if(mismatches<=10u)say("frame %llu: DESYNC: recorded mode %u race frames %u state %08x, now mode %u race frames %u state %08x",(unsigned long long)f,
                    want.mode,want.race_frames,want.hash,now.mode,now.race_frames,now.hash);
            }
        }
    }
    if(mode==Mode::Record&&stop_at_race&&race_ended){
        say("recording stopped at the race end (frame %llu); quitting",(unsigned long long)f);
        close();exit_flag=true;
    }
}
void InputReplay::close(){
    if(mode==Mode::Record&&file){
        std::vector<std::uint8_t> r;r.push_back(RecordEnd);put_le(r,frames,4);(void)std::fwrite(r.data(),1,r.size(),file);
        say("replay-result mode=record frames=%llu file=%s",(unsigned long long)frames,path.c_str());
    }
    if(file){std::fclose(file);file=nullptr;}
    if(mode==Mode::Play&&!finished)say("replay-result mode=play frames=%llu of %zu checkpoints=%llu mismatches=%llu first_mismatch=%lld status=STOPPED",
        (unsigned long long)frames,inputs.size(),(unsigned long long)checked,(unsigned long long)mismatches,mismatches?(long long)first_mismatch:-1ll);
    finished=true;
    if(log){std::fclose(log);log=nullptr;}
}
