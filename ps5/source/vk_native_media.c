// PacBrew media libraries use BSD entry points absent from the RADV SDK's
// import surface. Implement them through the available socket/locale APIs.
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stddef.h>
#include <sys/socket.h>
#include <time.h>
#include <ps5platform/libc.h>
#include <ps5platform/videoout.h>
#include <stdio.h>
#include <stdatomic.h>
#include <pthread.h>
// Temporary pacing investigation. Observe the shown flip argument after
// vblank, rather than treating a successful QueuePresent as a displayed image.
// Keep the last 128 refreshes per phase; no file I/O on either video thread.
enum { VIDEO_TRACE_PHASES=17, VIDEO_TRACE_SAMPLES=128 };
struct video_trace_sample {
    unsigned phase,game_frame;int wait_rc,status_rc;
    uint64_t observed_ns,submitted,status[PS5_VIDEO_OUT_FLIP_STATUS_WORDS];
};
static struct video_trace_sample video_trace[VIDEO_TRACE_PHASES][VIDEO_TRACE_SAMPLES];
static unsigned video_trace_counts[VIDEO_TRACE_PHASES];
struct video_trace_summary {
    uint64_t observations,errors,skipped,holds[5],last_shown,last_ns,min_interval_ns,max_interval_ns;
    unsigned run,continuous;
};
static struct video_trace_summary video_trace_summaries[VIDEO_TRACE_PHASES];
static atomic_uint video_trace_phase,video_trace_game_frame;
static atomic_int video_trace_handle=ATOMIC_VAR_INIT(-1),video_trace_started,video_trace_stop;
static atomic_ullong video_trace_submitted;
static pthread_t video_trace_thread;
static pthread_mutex_t video_trace_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t video_trace_changed=PTHREAD_COND_INITIALIZER;
static void* video_trace_poll(void* unused){
    (void)unused;
    pthread_mutex_lock(&video_trace_lock);
    while(!atomic_load(&video_trace_stop)){
        const unsigned phase=atomic_load(&video_trace_phase);
        if(!phase){
            pthread_cond_wait(&video_trace_changed,&video_trace_lock);continue;
        }
        const int handle=atomic_load(&video_trace_handle);
        pthread_mutex_unlock(&video_trace_lock);
        struct video_trace_sample sample={0};sample.phase=phase;
        sample.wait_rc=sceVideoOutWaitVblank(handle);
        struct timespec now={0,0};clock_gettime(CLOCK_MONOTONIC,&now);
        sample.observed_ns=(uint64_t)now.tv_sec*1000000000u+(uint64_t)now.tv_nsec;
        sample.status_rc=sceVideoOutGetFlipStatus(handle,sample.status);
        sample.submitted=atomic_load(&video_trace_submitted);
        sample.game_frame=atomic_load(&video_trace_game_frame);
        if(sample.wait_rc){const struct timespec delay={0,1000000};nanosleep(&delay,NULL);}
        pthread_mutex_lock(&video_trace_lock);
        if(phase==atomic_load(&video_trace_phase)){
            struct video_trace_summary* summary=&video_trace_summaries[phase];
            ++summary->observations;
            if(sample.wait_rc||sample.status_rc){++summary->errors;summary->continuous=0;}
            else{
                const uint64_t shown=sample.status[PS5_VIDEO_OUT_FLIP_STATUS_SHOWN_ARGUMENT];
                if(summary->continuous){
                    const uint64_t interval=sample.observed_ns-summary->last_ns;
                    if(!summary->min_interval_ns||interval<summary->min_interval_ns)summary->min_interval_ns=interval;
                    if(interval>summary->max_interval_ns)summary->max_interval_ns=interval;
                    if(shown==summary->last_shown)++summary->run;
                    else{
                        // The first hold of a phase may already have begun
                        // before observation. Count only complete holds.
                        if(summary->continuous>1)++summary->holds[summary->run<5?summary->run-1:4];
                        summary->continuous=2;
                        if(shown>summary->last_shown+1)summary->skipped+=shown-summary->last_shown-1;
                        summary->run=1;
                    }
                }else{summary->run=1;summary->continuous=1;}
                summary->last_shown=shown;summary->last_ns=sample.observed_ns;
            }
            video_trace[phase][video_trace_counts[phase]++%VIDEO_TRACE_SAMPLES]=sample;
        }
    }
    pthread_mutex_unlock(&video_trace_lock);return NULL;
}
void or2_ps5_video_trace_configure(unsigned phase,unsigned game_frame){
    if(phase>=VIDEO_TRACE_PHASES)phase=0;
    atomic_store(&video_trace_game_frame,game_frame);
    if(phase==atomic_load(&video_trace_phase)&&(!phase||atomic_load(&video_trace_started)))return;
    pthread_mutex_lock(&video_trace_lock);
    if(phase!=atomic_load(&video_trace_phase)){
        const unsigned previous=atomic_load(&video_trace_phase);
        if(previous<VIDEO_TRACE_PHASES)video_trace_summaries[previous].continuous=0;
        video_trace_summaries[phase].continuous=0;
    }
    atomic_store(&video_trace_phase,phase);
    if(phase&&!atomic_load(&video_trace_started)&&atomic_load(&video_trace_handle)>=0){
        atomic_store(&video_trace_stop,0);
        if(pthread_create(&video_trace_thread,NULL,video_trace_poll,NULL)==0)atomic_store(&video_trace_started,1);
    }
    pthread_cond_broadcast(&video_trace_changed);pthread_mutex_unlock(&video_trace_lock);
}
int or2_ps5_video_trace_dump(const char* path){
    FILE* file=fopen(path,"wb");if(!file)return -1;
    fprintf(file,"# Vblank observations v1; 1=60fps race; Cape approach: 2/3/4=120fps moving/paused/resumed, 6/7/8=60fps; Cape goal adds 8 to its approach phase.\n");
    fprintf(file,"phase,sample,game_frame,observed_ns,submitted,shown,wait_rc,status_rc");
    for(unsigned k=0;k<PS5_VIDEO_OUT_FLIP_STATUS_WORDS;++k)fprintf(file,",status_%u",k);
    fputc('\n',file);
    pthread_mutex_lock(&video_trace_lock);
    // Whole-run totals survive the bounded detail ring and repeated dumps.
    // Hold lengths are raw refresh counts: 2 is normal for 60 FPS at 120 Hz,
    // 1 at 60 Hz. Report polling intervals/errors alongside the flip results.
    for(unsigned phase=1;phase<VIDEO_TRACE_PHASES;++phase){
        const struct video_trace_summary* s=&video_trace_summaries[phase];
        if(s->observations)fprintf(file,"# totals phase=%u observations=%llu errors=%llu skipped=%llu holds_1=%llu holds_2=%llu holds_3=%llu holds_4=%llu holds_5plus=%llu poll_min_ns=%llu poll_max_ns=%llu\n",
            phase,(unsigned long long)s->observations,(unsigned long long)s->errors,(unsigned long long)s->skipped,
            (unsigned long long)s->holds[0],(unsigned long long)s->holds[1],(unsigned long long)s->holds[2],
            (unsigned long long)s->holds[3],(unsigned long long)s->holds[4],
            (unsigned long long)s->min_interval_ns,(unsigned long long)s->max_interval_ns);
    }
    for(unsigned phase=1;phase<VIDEO_TRACE_PHASES;++phase){
      const unsigned first=video_trace_counts[phase]>VIDEO_TRACE_SAMPLES?video_trace_counts[phase]-VIDEO_TRACE_SAMPLES:0;
      for(unsigned i=first;i<video_trace_counts[phase];++i){
        const struct video_trace_sample* s=&video_trace[phase][i%VIDEO_TRACE_SAMPLES];
        fprintf(file,"%u,%u,%u,%llu,%llu,%llu,%x,%x",phase,i,s->game_frame,
                (unsigned long long)s->observed_ns,(unsigned long long)s->submitted,
                (unsigned long long)s->status[PS5_VIDEO_OUT_FLIP_STATUS_SHOWN_ARGUMENT],(unsigned)s->wait_rc,(unsigned)s->status_rc);
        for(unsigned k=0;k<PS5_VIDEO_OUT_FLIP_STATUS_WORDS;++k)fprintf(file,",%llu",(unsigned long long)s->status[k]);
        fputc('\n',file);
      }
    }
    pthread_mutex_unlock(&video_trace_lock);
    const int error=ferror(file);fclose(file);return error?-1:0;
}
void or2_ps5_video_trace_shutdown(void){
    if(!atomic_load(&video_trace_started))return;
    pthread_mutex_lock(&video_trace_lock);atomic_store(&video_trace_stop,1);
    pthread_cond_broadcast(&video_trace_changed);pthread_mutex_unlock(&video_trace_lock);
    pthread_join(video_trace_thread,NULL);atomic_store(&video_trace_started,0);
}
// Bounded native presentation diagnostics: the WSI flip runs on its own
// thread, so a successful QueuePresent does not expose VideoOut's result.
extern int __real_sceVideoOutSubmitFlip(int32_t,int32_t,uint32_t,int64_t);
int __wrap_sceVideoOutSubmitFlip(int32_t handle,int32_t buffer,uint32_t mode,int64_t argument){
    const int result=__real_sceVideoOutSubmitFlip(handle,buffer,mode,argument);
    if(result==0){atomic_store(&video_trace_handle,handle);atomic_store(&video_trace_submitted,(uint64_t)argument);}
    static unsigned reports;
    if(reports<4){++reports;uint64_t status[PS5_VIDEO_OUT_FLIP_STATUS_WORDS]={0};
        const int status_rc=sceVideoOutGetFlipStatus(handle,status);
        fprintf(stdout,"[vk-flip] handle=%d buffer=%d serial=%lld rc=%08x status=%08x shown=%llu\n",
                handle,buffer,(long long)argument,(unsigned)result,(unsigned)status_rc,
                (unsigned long long)status[PS5_VIDEO_OUT_FLIP_STATUS_SHOWN_ARGUMENT]);}
    return result;
}
// A setjmp wrapper must not add a stack frame: its saved return address belongs
// to the caller. Tail trampolines also give the title converter real imports.
__asm__(".text\n"
        ".globl or2_ps5_setjmp\n.type or2_ps5_setjmp,@function\n"
        "or2_ps5_setjmp:\n jmp setjmp@PLT\n.size or2_ps5_setjmp,.-or2_ps5_setjmp\n"
        ".globl or2_ps5_longjmp\n.type or2_ps5_longjmp,@function\n"
        "or2_ps5_longjmp:\n jmp longjmp@PLT\n.size or2_ps5_longjmp,.-or2_ps5_longjmp\n");
int or2_ps5_mb_cur_max(void){return ps5____mb_cur_max_l(NULL);}
ssize_t or2_ps5_sendmmsg(int fd,struct mmsghdr* messages,size_t count,int flags){
    size_t i;
    for(i=0;i<count;++i){const ssize_t sent=sendmsg(fd,&messages[i].msg_hdr,flags);
        if(sent<0)return i?(ssize_t)i:-1;messages[i].msg_len=(unsigned)sent;}
    return (ssize_t)i;
}
ssize_t or2_ps5_recvmmsg(int fd,struct mmsghdr* messages,size_t count,int flags,const struct timespec* timeout){
    struct timespec start={0,0};
    if(timeout&&(timeout->tv_sec<0||timeout->tv_nsec<0||timeout->tv_nsec>=1000000000)){errno=EINVAL;return -1;}
    if(timeout&&clock_gettime(CLOCK_MONOTONIC,&start)<0)return -1;
    size_t i;
    for(i=0;i<count;++i){
        if(timeout&&!(flags&MSG_DONTWAIT)){
            struct timespec now;if(clock_gettime(CLOCK_MONOTONIC,&now)<0)return i?(ssize_t)i:-1;
            double remaining=(double)timeout->tv_sec*1000+timeout->tv_nsec/1000000.0-
                ((double)(now.tv_sec-start.tv_sec)*1000+(now.tv_nsec-start.tv_nsec)/1000000.0);
            if(remaining<0)remaining=0;const int milliseconds=remaining>INT_MAX?INT_MAX:(int)(remaining+0.999999);
            struct pollfd p={fd,POLLIN,0};const int ready=poll(&p,1,milliseconds);
            if(ready<0)return i?(ssize_t)i:-1;if(!ready)return (ssize_t)i;
        }
        const ssize_t received=recvmsg(fd,&messages[i].msg_hdr,flags&~MSG_WAITFORONE);
        if(received<0)return i?(ssize_t)i:-1;messages[i].msg_len=(unsigned)received;
        if(flags&MSG_WAITFORONE)flags|=MSG_DONTWAIT;
    }
    return (ssize_t)i;
}
