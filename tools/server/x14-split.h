#pragma once
#include <filesystem>
#ifdef __ANDROID__
#include <android/log.h>
#endif

// Only sequence state crosses the boundary. All calls run on the slot owner.
struct x14_split {
    llama_model_ptr weights;
    llama_context_ptr cpu;
    bool decoding = false;
    int steps = 0;
    int64_t elapsed = 0;
    void reset() {
        cpu.reset();
        weights.reset();
        decoding = false;
    }
    bool init(const common_params &p, const llama_model *target) {
        reset();
#ifdef __ANDROID__
        namespace fs = std::filesystem;
        const fs::path file(p.model.path);
        if (!p.no_kv_offload || p.n_parallel != 1 || file.filename() != "qwen4-les-hexagon.gguf"
                || file.parent_path().parent_path().filename() != "qwen4-35b-a3b-q2k") return true;
        const auto standard = file.parent_path().parent_path().parent_path() /
            "qwen4-35b-a3b-q2k-std/Qwen4-35B-A3B-Q2_K.gguf";
        std::error_code ec;
        if (fs::file_size(standard,ec) != 23787228384ULL || ec) {
            __android_log_print(ANDROID_LOG_ERROR,"X14","Missing standard CPU Q2_K file");
            return false;
        }
        auto mp = llama_model_default_params();
        static ggml_backend_dev_t host_only[] = {nullptr};
        mp.devices = host_only;
        mp.n_gpu_layers = 0;
        mp.use_mmap = true;
        mp.use_extra_bufts = false;
        mp.no_host = true;
        mp.load_mode = LLAMA_LOAD_MODE_MMAP;
        weights.reset(llama_model_load_from_file(standard.c_str(),mp));
        if (!weights || llama_model_n_layer(weights.get()) != llama_model_n_layer(target) ||
            llama_model_n_embd(weights.get()) != llama_model_n_embd(target) ||
            llama_vocab_n_tokens(llama_model_get_vocab(weights.get())) !=
            llama_vocab_n_tokens(llama_model_get_vocab(target))) return false;
        auto cp = common_context_params_to_llama(p);
        cp.offload_kqv = false;
        cp.op_offload = false;
        cp.n_threads = cp.n_threads_batch = 4;
        cp.n_ubatch = 1;
        cpu.reset(llama_init_from_model(weights.get(),cp));
        __android_log_print(ANDROID_LOG_INFO,"X14","CPU decoder ready=%d ctx=%u",!!cpu,cp.n_ctx);
        return !!cpu;
#else
        return true;
#endif
    }
    static bool transfer(llama_context *src,llama_context *dst) {
        llama_synchronize(src);
        llama_memory_clear(llama_get_memory(dst),false);
        if (llama_memory_seq_pos_max(llama_get_memory(src),0)<0) return true;
        size_t size=llama_state_seq_get_size(src,0);
        if (!size || size>1024ull*1024*1024) return false;
        std::vector<uint8_t> buf(size);
        const size_t written=llama_state_seq_get_data(src,buf.data(),size,0);
        if (!written || written>size) return false;
        const size_t used=llama_state_seq_set_data(dst,buf.data(),written,0);
#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO,"X14","state bytes=%zu restored=%zu pos=%d -> %d",written,used,
          llama_memory_seq_pos_max(llama_get_memory(src),0),llama_memory_seq_pos_max(llama_get_memory(dst),0));
#endif
        return used==written && llama_memory_seq_pos_max(llama_get_memory(src),0)==llama_memory_seq_pos_max(llama_get_memory(dst),0);
    }
    int run(llama_context *htp, llama_batch batch, bool generation) {
        if (!cpu || (!generation && batch.n_tokens>1)) return llama_decode(htp,batch);
        if (!decoding) {
            if (!transfer(htp,cpu.get())) return -1;
            decoding=true;
            steps=0;
            elapsed=0;
        }
        auto start=ggml_time_us();
        int rc=llama_decode(cpu.get(),batch);
        llama_synchronize(cpu.get());
        elapsed+=ggml_time_us()-start;
        ++steps;
#ifdef __ANDROID__
        if (steps<=3 || steps%8==0 || rc)
            __android_log_print(ANDROID_LOG_INFO,"X14","cpu steps=%d us=%lld rc=%d",steps,(long long)elapsed,rc);
#endif
        return rc;
    }
    bool finish(llama_context *htp) {
        if (!decoding) return true;
        decoding=false;
#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO,"X14","decode end steps=%d us=%lld",steps,(long long)elapsed);
#endif
        return transfer(cpu.get(),htp);
    }
};
