#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdlib>
#include <mutex>
#include <pthread.h>
#include <emscripten.h>
#include "final_profile.h"
#include <emscripten/threading.h>

namespace glide_batch {
// The game hands over copied checked window-coordinate records. The worker
// input contains neither guest addresses nor WebGL object handles.
struct Triangle {
    std::array<driver_glide3::DriverVertex,3> vertices;
    float w;
};
struct Prepared {
    std::array<driver_glide3::GPUVertex,3> vertices;
    bool visible;
};
struct State { int depth, cull; };

inline bool valid(const Triangle& triangle,int depth) {
    for (const auto& v:triangle.vertices) {
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.q) || !std::isfinite(v.s) || !std::isfinite(v.t) ||
            v.q<=0 || v.z<0 || v.z>65535 || (depth==2 && (v.y< -2048 || v.y>2047))) return false;
    }
    return true;
}

inline Prepared prepare(const Triangle& input,State state) {
    const auto& [a,b,c]=input.vertices;
    const double area=(double(a.x)-b.x)*(double(b.y)-c.y)-(double(b.x)-c.x)*(double(a.y)-b.y);
    Prepared out{};
    out.visible=area!=0 && !(state.cull==1 && area<0) && !(state.cull==2 && area>0);
    if (!out.visible) return out;
    for (size_t i=0;i<3;++i) {
        const auto& v=input.vertices[i];
        const auto d=driver_glide3::referenceDepth(state.depth,v.z,v.q,v.y,input.w);
        // Invariants established synchronously while capturing the command.
        if (!d) std::abort();
        const auto color=v.argb;
        out.vertices[i]={v.x,v.y,*d,v.q,float((color>>16)&255)/255,float((color>>8)&255)/255,
            float(color&255)/255,float(color>>24)/255,v.s,v.t};
    }
    return out;
}

// Input is immutable until finish(). An overlapped job contains a prefix of
// the already reserved queue. The owner can append in its disjoint suffix.
class Pool {
    struct WorkTime { double execute=0, admission=0, completionLock=0; };
    struct Worker {
        pthread_t id{};
        Pool* pool=nullptr;
        size_t lane=0, joinAfter=0;
        WorkTime time;
    };
    std::array<Worker, 3> workers_{};
    std::mutex mutex_;
    std::condition_variable ready_, done_;
    const Triangle* input_=nullptr;
    Prepared* output_=nullptr;
    State state_{};
    size_t spawned_=0, lanes_=1, size_=0, generation_=0, finished_=0;
    bool stopped_=false, unavailable_=false, includeOwner_=true, profiling_=false;
    double published_=0;

    void calculateLane(size_t lane) {
        const size_t ordinal=includeOwner_ ? lane : lane-1;
        const size_t count=includeOwner_ ? lanes_ : lanes_-1;
        calculate(input_, output_, state_, size_*ordinal/count, size_*(ordinal+1)/count);
    }

    static void* entry(void* raw) {
        auto& worker=*static_cast<Worker*>(raw);
        auto& pool=*worker.pool;
        auto seen=worker.joinAfter;
        std::unique_lock<std::mutex> lock(pool.mutex_);
        for (;;) {
            pool.ready_.wait(lock,[&]{return pool.stopped_ || seen!=pool.generation_;});
            if (pool.stopped_) return nullptr;
            seen=pool.generation_;
            if (worker.lane>=pool.lanes_) continue;
            const bool record=pool.profiling_;
            auto began=record ? emscripten_get_now() : 0.;
            auto admission=record ? began-pool.published_ : 0.;
            lock.unlock();
            pool.calculateLane(worker.lane);
            const auto end=record ? emscripten_get_now() : 0.;
            lock.lock();
            if (record) worker.time={end-began, admission, emscripten_get_now()-end};
            if (++pool.finished_==pool.lanes_-1) pool.done_.notify_one();
        }
    }

    size_t ensure(unsigned wanted) {
        if (wanted<2 || emscripten_is_main_browser_thread() || !emscripten_has_threading_support()) return 1;
        if (spawned_+1>=wanted || unavailable_) return std::min(size_t(wanted),spawned_+1);
        pthread_attr_t attr;
        if (pthread_attr_init(&attr)) return spawned_+1;
        const int stack=pthread_attr_setstacksize(&attr,256*1024);
        while (!stack && spawned_+1<wanted) {
            auto& worker=workers_[spawned_];
            worker.pool=this;
            worker.lane=spawned_+1;
            worker.joinAfter=generation_;
            if (pthread_create(&worker.id,&attr,entry,&worker)) break;
            ++spawned_;
        }
        unavailable_=spawned_+1<wanted;
        pthread_attr_destroy(&attr);
        return spawned_+1;
    }

    static unsigned team(size_t count, unsigned wanted) {
        if (count<192) return 1;
        if (count<384) return std::min(wanted,2u);
        return wanted;
    }

    void publish(const Triangle* input,Prepared* output,size_t size,State state,size_t lanes,bool owner) {
        const bool record=final_perf::active & final_perf::Profile;
        const auto begin=record ? emscripten_get_now() : 0.;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            input_=input;
            output_=output;
            size_=size;
            state_=state;
            lanes_=lanes;
            includeOwner_=owner;
            profiling_=record;
            finished_=0;
            published_=record ? emscripten_get_now() : 0.;
            ++generation_;
        }
        ready_.notify_all();
        if (record) final_perf::counts.setup+=emscripten_get_now()-begin;
    }

public:
    ~Pool() {
        if (!spawned_) return;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            stopped_=true;
        }
        ready_.notify_all();
        for (size_t i=0;i<spawned_;++i) pthread_join(workers_[i].id,nullptr);
    }

    static void calculate(const Triangle* input,Prepared* output,State state,size_t begin,size_t end) {
        for (size_t i=begin;i<end;++i) output[i]=prepare(input[i],state);
    }
    static void owner(const Triangle* input,Prepared* output,State state,size_t begin,size_t end) {
        if (begin==end) return;
        const bool record=final_perf::active & final_perf::Profile;
        const auto started=record ? emscripten_get_now() : 0.;
        calculate(input,output,state,begin,end);
        if (record) {
            final_perf::counts.work[0]+=emscripten_get_now()-started;
            ++final_perf::counts.jobs[0];
        }
    }

    size_t prelaunch(const Triangle* input,Prepared* output,size_t count,State state,unsigned wanted) {
        const auto lanes=ensure(team(count,wanted));
        if (lanes==1) return 0;
        publish(input,output,count,state,lanes,false);
        return lanes;
    }

    double finish() {
        const double begin=emscripten_get_now();
        std::unique_lock<std::mutex> lock(mutex_);
        done_.wait(lock,[&]{return finished_==lanes_-1;});
        const double waited=emscripten_get_now()-begin;
        if (profiling_) {
            auto& metrics=final_perf::counts;
            metrics.join+=waited;
            for (size_t i=1;i<lanes_;++i) {
                const auto& time=workers_[i-1].time;
                metrics.work[i]+=time.execute;
                metrics.delay[i]+=time.admission;
                metrics.lock[i]+=time.completionLock;
                ++metrics.jobs[i];
            }
        }
        return waited;
    }

    struct Sample { size_t lanes; double wait; };
    Sample run(const Triangle* input,Prepared* output,size_t size,State state,unsigned wanted) {
        const auto lanes=ensure(team(size,wanted));
        if (lanes==1) {
            owner(input,output,state,0,size);
            return {1,0};
        }
        publish(input,output,size,state,lanes,true);
        owner(input,output,state,0,size/lanes);
        return {lanes,finish()};
    }
};
}
