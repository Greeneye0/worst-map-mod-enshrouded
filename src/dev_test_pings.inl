// Development preview only. Append to the local draw list after all real
// senders, never to game state. A one-shot request contains this PID and
// duration in seconds (zero clears). Dismissal stays local to each preview.
unsigned AppendTestPings(Ping* next,unsigned used,uint8_t* client,bool here,float x,float y,float z) {
    static Ping samples[3]{};
    static uint64_t poll=0,until=0;
    const auto now=GetTickCount64();
    if(now>=poll && here){
        poll=now+500;
        const std::string path=greeneye::SavePath("dev-test-pings.request");
        if(FILE* request=std::fopen(path.c_str(),"r")){
            unsigned pid=0,seconds=0;
            int read=std::fscanf(request,"%u %u",&pid,&seconds);
            std::fclose(request);
            if(read==2 && pid==GetCurrentProcessId() && seconds<=3600 && DeleteFileA(path.c_str())){
                until=now+seconds*1000ull;
                constexpr float offsets[][2]={{-45,-28},{78,-52},{18,135}};
                for(unsigned i=0;i<3;++i){
                    auto& p=samples[i];
                    p={};
                    p.owner=101+i;
                    p.stamp=now+i;
                    p.x=p.nativeX=x+offsets[i][0];
                    p.z=p.nativeZ=z+offsets[i][1];
                }
                if(g_log)g_log("Test pings: %u local previews near %.1f %.1f for %u seconds",seconds?3:0,x,z,seconds);
            }
        }
    }
    if(!here){until=0;return used;}
    if(now>=until)return used;
    for(auto& sample:samples){
        if(used==16)break;
        for(unsigned j=0;j<count;++j)
            if(list[j].owner==sample.owner && list[j].stamp==sample.stamp) sample=list[j];
        if(sample.hidden)continue;
        Resolve(sample,client,here,x,y,z,now);
        if(!sample.hidden)next[used++]=sample;
    }
    return used;
}
