    enum class QueueResult { Queued, Original, Failed };
    QueueResult queueTriangle(const DrawState& state,const std::array<const uint8_t*,3>& bytes) {
        const auto mode=glide_batch::active;
        if (!mode || !serializedLease || !applied || state.revision!=lastAcceptedRevision ||
            source!=lastAcceptedSource || appliedState.fogData.level!=win32::webFogLevel() ||
            !state.canonicalWindowLayout() || !appliedState.canonicalWindowLayout() || diagnostics::verbose || diagnostics::primitiveChecks ||
            !diagnostics::batching || graphics_audit::enabled ||
            frame_capture::phase.load(std::memory_order_relaxed)!=0 || glide3_race::needsWitness()) return QueueResult::Original;
        if (!drawQueue.empty() && (drawQueue.size()==queueCapacity || queueMode!=mode || queueCategory!=cost::current)) {
            if (!materializeQueue()) return QueueResult::Failed;
        }
        glide_batch::Triangle triangle;
        for (unsigned i=0;i<3;++i) std::memcpy(&triangle.vertices[i],bytes[i],sizeof(DriverVertex));
        const int depth=*appliedState.depthMode;
        if (!glide_batch::valid(triangle,depth)) return QueueResult::Original;
        if (depth==2) wState.triangle(triangle.vertices[0].q,triangle.vertices[1].q,triangle.vertices[2].q);
        triangle.w=wState.scale;
        if (drawQueue.empty()) {
            queueMode=mode;
            queueCategory=cost::current;
            // Cull polarity is CPU-only and can change while WebGL state
            // still matches. Capture it from the current guest draw.
            queuedState={depth,*state.cull};
            if (!drawQueue.capacity()) drawQueue.reserve(queueCapacity);
        }
        drawQueue.push_back(triangle);
        const auto flags=final_perf::active;
        if(flags&final_perf::Profile) {
            final_perf::counts.packedBytes+=sizeof(triangle.vertices);
            ++final_perf::counts.packed;
        }
        if((flags&final_perf::Overlap) && (mode&7)>1 && !asyncPrefix &&
            drawQueue.size()==final_perf::blockSize.load(std::memory_order_relaxed)) {
            if(preparedQueue.size()<queueCapacity) preparedQueue.resize(queueCapacity);
            asyncLanes=preparePool.prelaunch(drawQueue.data(),preparedQueue.data(),drawQueue.size(),queuedState,mode&7);
            if(asyncLanes) {
                asyncPrefix=drawQueue.size();
                if(flags&final_perf::Profile) final_perf::counts.prefix+=asyncPrefix;
            }
        }
        ++glide_batch::metrics.triangles;
        cost::primitive(false,3);
        return QueueResult::Queued;
    }
