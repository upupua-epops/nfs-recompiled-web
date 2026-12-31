    static constexpr size_t queueCapacity=1024;
    std::vector<glide_batch::Triangle> drawQueue;
    std::vector<glide_batch::Prepared> preparedQueue;
    glide_batch::Pool preparePool;
    size_t asyncPrefix=0, asyncLanes=0;
    unsigned queueMode=0;
    uint64_t lastAcceptedRevision=0;
    std::optional<uint32_t> lastAcceptedSource;
    cost::Category queueCategory=cost::Unknown;
    glide_batch::State queuedState{};

    bool materializeQueue() {
        if (drawQueue.empty()) return true;
        if (!applied || !device.onOwnerThread() || device.token()!=programContext) return false;
        const size_t count=drawQueue.size();
        if(final_perf::active&final_perf::Profile) ++final_perf::counts.lotSizes[(count-1)/64];
        const auto state=queuedState;
        const double begin=emscripten_get_now();
        glide_batch::Pool::Sample timing;
        if(asyncPrefix) {
            preparePool.owner(drawQueue.data(),preparedQueue.data(),state,asyncPrefix,count);
            timing={asyncLanes,preparePool.finish()};
            asyncPrefix=asyncLanes=0;
        } else {
            if(preparedQueue.size()<count) preparedQueue.resize(count);
            timing=preparePool.run(drawQueue.data(),preparedQueue.data(),count,state,queueMode&7);
        }
        const double preparedAt=emscripten_get_now();
        auto& metrics=glide_batch::metrics;
        metrics.prepare+=preparedAt-begin;
        metrics.wait+=timing.wait;
        ++metrics.batches[timing.lanes];
        if (queueMode&8) {
            for (size_t i=0;i<count;++i) {
                const auto& input=drawQueue[i];
                const auto& output=preparedQueue[i];
                std::array<GPUVertex,3> reference;
                for (unsigned v=0;v<3;++v) {
                    reference[v]=*appliedState.decode(reinterpret_cast<const uint8_t*>(&input.vertices[v]));
                    auto& p=reference[v];
                    p.z=*referenceDepth(state.depth,p.z,p.q,p.y,input.w);
                }
                const auto& [a,b,c]=reference;
                const double area=(double(a.x)-b.x)*(double(b.y)-c.y)-(double(b.x)-c.x)*(double(a.y)-b.y);
                const bool culled=area==0 || (state.cull==1 && area<0) || (state.cull==2 && area>0);
                ++metrics.compared;
                if (output.visible==culled || (output.visible && std::memcmp(reference.data(),output.vertices.data(),sizeof(reference)))) {
                    ++metrics.mismatches;
                    std::fputs("[glide-batch-mismatch] packed draw diverged from original path\n",stderr);
                    return false;
                }
            }
        }
        unsigned visible=0;
        for (size_t i=0;i<count;++i) {
            const auto& triangle=preparedQueue[i];
            if (!triangle.visible) continue;
            if (!batch.fits(3)) {
                diagnostics::add(diagnostics::BatchCapacityBreaks);
                if (!flushVertices()) return false;
            }
            batchCategory=batch.empty()?queueCategory:cost::merge(batchCategory,queueCategory);
            NFS2_ASSERT(batch.append(triangle.vertices));
            ++visible;
        }
        diagnostics::add(diagnostics::Triangles,count);
        diagnostics::add(*appliedState.renderBuffer?diagnostics::DrawBack:diagnostics::DrawFront,count);
        if (state.depth) diagnostics::add(diagnostics::DepthDraws,count);
        if (*appliedState.blend!=std::array<uint32_t,4>{4,0,4,0}) diagnostics::add(diagnostics::BlendDraws,count);
        diagnostics::add(diagnostics::StateReuses,visible);
        if (visible) {
            drawSerial+=visible;
            lastRevision=lastAcceptedRevision;
            lastSource=lastAcceptedSource.value_or(0);
            lastLine=false;
        }
        metrics.visible+=visible;
        metrics.commit+=emscripten_get_now()-preparedAt;
        drawQueue.clear();
        return true;
    }
