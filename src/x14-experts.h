#pragma once
#ifdef __ANDROID__
#include <android/log.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <array>
#include <cstring>
#include <sys/uio.h>
#include <unistd.h>
#include <cstdio>

// One cache per model instance. File descriptors belong to the immutable
// expert readers and remain open throughout the instance's lifetime.
class x14_expert_cache {
    static constexpr size_t stride = 344064 * 3;
    struct entry {
        int fd = -1;
        size_t offset = 0;
        uint64_t age = 0;
        std::unique_ptr<unsigned char[]> data;
    };
    struct shard { std::mutex lock; std::array<entry, 20> slots; };
    std::array<shard, 64> shards;
    std::atomic<uint64_t> reads{0}, hits{0};
public:
    bool enabled = false;
    template<class Read>
    bool serve(int fd, size_t offset, iovec *v, int n, Read read) {
        if (!enabled || n <= 0 || n%3 || offset%stride) return false;
        for (int j=0; j<n; j+=3)
            if (v[j].iov_len + v[j+1].iov_len + v[j+2].iov_len != stride) return false;
        for (int j=0; j<n; j+=3,offset+=stride) {
            auto &s = shards[(fd*37u + offset/stride)%shards.size()];
            const uint64_t age = ++reads;
            std::unique_lock<std::mutex> guard(s.lock);
            entry *found = nullptr;
            for (auto &e:s.slots) if (e.fd==fd && e.offset==offset) {found=&e;break;}
            if (!found) {
                guard.unlock();
                read(offset,v+j);
                guard.lock();
                entry *victim=&s.slots.front();
                for (auto &e:s.slots) if (e.age<victim->age) victim=&e;
                if (!victim->data) {
                    long available = 0;
                    if (FILE *f=fopen("/proc/meminfo","r")) {
                        char line[128];
                        while (fgets(line,sizeof(line),f))
                            if (sscanf(line,"MemAvailable: %ld",&available)==1) break;
                        fclose(f);
                    }
                    if (available < 1800*1024) continue;
                    victim->data.reset(new(std::nothrow) unsigned char[stride]);
                    if (!victim->data) continue;
                }
                victim->fd=fd; victim->offset=offset; victim->age=age;
                size_t pos=0;
                for(int i=j;i<j+3;i++){
                    memcpy(victim->data.get()+pos,v[i].iov_base,v[i].iov_len);pos+=v[i].iov_len;
                }
            } else {
                ++hits;
                found->age=age;
                size_t pos=0;
                for(int i=j;i<j+3;i++){
                    memcpy(v[i].iov_base,found->data.get()+pos,v[i].iov_len);pos+=v[i].iov_len;
                }
            }
            if (age%4096==0) __android_log_print(ANDROID_LOG_INFO,"X14","expert RAM hits=%llu requests=%llu",
                (unsigned long long)hits.load(),(unsigned long long)age);
        }
        return true;
    }
};
#endif
